#!/usr/bin/env python3
"""Offline coverage-maximizing branch-vector harvester for low-coverage ASM functions.

Uses difftest.py's C++ FastContext corpus-guided mutator (with cmplog constants from
each function's own disassembly) to find the MINIMAL set of deterministic mutations
on recorded samples that:
  1. Strictly unlock new original instructions inside the target function's bounds, AND
  2. Pass bit-exact Original-vs-C verification in BOTH FastContext and oracle.run_oracle().

Saves compact deterministic recipes to tests/unit/data/branch_vectors.json so
tests/unit/test_deep_branch_coverage.py can replay them deterministically forever
with zero randomness and fast execution.
"""
from __future__ import annotations

import argparse
import json
import pathlib
import random
import sys
import time

REPO_ROOT = pathlib.Path(__file__).resolve().parent.parent
if str(REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(REPO_ROOT))

from tools import difftest as dt
from ps2tr import names
from ps2tr.r5900_fast import CTX_MATCH
from tests.oracle import TestCase, list_samples, run_oracle

OUT_PATH = REPO_ROOT / "tests" / "unit" / "data" / "branch_vectors.json"


def apply_compact_muts(tc: TestCase, muts: list[list]) -> None:
    """Apply compact serialized mutations [['m', addr, w, new], ['r', reg, new], ['f', reg, new]]."""
    for mu in muts:
        kind = mu[0]
        if kind == "m":
            addr, w, val = mu[1], mu[2], mu[3]
            bs = int(val).to_bytes(w, "little")
            if addr >= 0x70000000:
                off = addr - 0x70000000
                tc.st["spr"][off:off + w] = bs
            else:
                tc.write_bytes(addr, bs)
        elif kind == "r":
            reg, val = mu[1], mu[2]
            tc.set_reg(reg, val)
        elif kind == "f":
            reg, val = mu[1], mu[2]
            tc.st["fpr"][reg] = val & 0xFFFFFFFF


def compact_muts(muts: list[tuple]) -> list[list]:
    """Strip redundant 'old' values and coalesce repeated edits to the same slot."""
    out: list[list] = []
    seen_idx: dict[tuple, int] = {}
    for mu in muts:
        if mu[0] == "m":
            key = ("m", int(mu[1]), int(mu[2]))
            entry = ["m", int(mu[1]), int(mu[2]), int(mu[4])]
        elif mu[0] == "r":
            key = ("r", int(mu[1]))
            entry = ["r", int(mu[1]), int(mu[3])]
        else:
            key = ("f", int(mu[1]))
            entry = ["f", int(mu[1]), int(mu[3])]
        if key in seen_idx:
            out[seen_idx[key]] = entry
        else:
            seen_idx[key] = len(out)
            out.append(entry)
    return out


def find_target_addrs(threshold: float = 80.0, kind: str = "asm", report_path: pathlib.Path | None = None) -> list[str]:
    """Return functions of `kind` ('asm'|'c'|'all') with < threshold% cov in report_path, sorted by uncovered insns."""
    rpt_path = report_path or (REPO_ROOT / "work" / "test_report.json")
    cov = (json.loads(rpt_path.read_text()).get("coverage") or {}) if rpt_path.exists() else {}
    work = REPO_ROOT / "work"
    targets: list[tuple[int, str]] = []
    # Skip ASM functions already pushed >=85% by test_deep_asm_handcrafted / handcrafted_2
    already_high = {
        "00162670", "00135E90", "001463D0", "0012D0C0", "001733A0", "00182120",
        "001424C0", "00134C40", "001218D0", "0011FAA0", "001378D0", "001573D0",
        "00161DC0", "00170A70", "00183C10", "001A8BD0", "00120E60", "0016C3A0",
        "0019A3A0",  # documented benign stale spill in _accepted.json
    }
    for addr_i, p in names.all_source_paths():
        addr = f"{addr_i:08X}"
        if addr in already_high:
            continue
        txt = p.read_text(errors="ignore")
        is_asm = ("__attribute__((naked))" in txt or "__asm__" in txt or "asm volatile" in txt or "asm(" in txt)
        if kind == "asm" and not is_asm:
            continue
        if kind == "c" and is_asm:
            continue
        samps = list_samples(addr)
        if not samps:
            continue
        c = cov.get(addr)
        if not c:
            if kind == "asm":
                targets.append((1000, addr))
        elif c["pct"] < threshold:
            targets.append((c["total"] - c["covered"], addr))
    targets.sort(key=lambda x: -x[0])
    return [a for _, a in targets]


def harvest_one(
    ctx,
    tpages: set[int],
    addr: str,
    *,
    max_samples: int = 5,
    cases_per_sample: int = 300,
    max_insns: int = 500_000,
    time_cap: float = 8.0,
    max_keep: int = 20,
    seed: int = 42,
    existing_vecs: list[dict] | None = None,
    fast_verify: bool = False,
    mismatches_out: list[tuple[str, str, list[list]]] | None = None,
) -> tuple[list[dict], int, int, int]:
    """Harvest minimal verified coverage-increasing vectors for one function.
    Returns (vectors, base_cov, final_cov, total_insns)."""
    from ps2tr.r5900_fast import CTX_MISMATCH
    src = names.source_path(addr)
    opt = dt._best_opt(addr)
    orig_addr = int(addr, 16)
    f_lo, f_hi = dt._func_bounds(orig_addr)
    total_insns = (f_hi - f_lo) // 4
    samples = list_samples(addr)[:max_samples]
    if not samples:
        return [], 0, 0, total_insns

    try:
        segs, entry = dt.build_c(addr, src, opt)
    except Exception:
        return [], 0, 0, total_insns

    from tests.oracle import _return_kind_fixed
    ret = _return_kind_fixed(src, addr)
    consts = dt._func_consts(orig_addr)
    ctx.set_c_segs(segs)

    t0 = time.time()
    first = True
    candidates: list[tuple[str, list[list], int]] = []
    base_pcs: set[int] = set()
    recorded_mm = False

    for sp in samples:
        if time.time() - t0 > time_cap:
            break
        st_raw, raw_ram, spr_b = dt._load_sample_sparse(sp)
        ctx.load_sample_sparse(st_raw, raw_ram, spr_b)
        bres, reads = ctx.vary_base(orig_addr, f_lo, f_hi, max_insns, True, reset_cov=first)
        if bres.verdict != CTX_MATCH:
            continue
        if first:
            base_pcs = set(ctx.get_cov(False))
        else:
            base_pcs |= set(ctx.get_cov(False))
        first = False
        sp0 = st_raw["gpr"][29] & dt.M32
        present = (tpages | set(st_raw["page_list"])) if "page_list" in st_raw else None
        slots, wts = dt._slots(reads, present, sp0)
        corpus: list[list[tuple]] = [[]]
        prev_n = len(ctx.get_cov(True))
        for k in range(cases_per_sample):
            if time.time() - t0 > time_cap:
                break
            rng = random.Random(f"{seed}:{addr}:{sp.stem}:{k}")
            parent = corpus[-1] if len(corpus) > 1 and rng.random() < 0.5 else rng.choice(corpus)
            muts = parent + dt._new_muts_ctx(ctx, st_raw, parent, slots, wts, rng, consts)
            if len(muts) == len(parent):
                continue
            vr = ctx.vary_case(muts, orig_addr, entry, ret, max_insns, True, True, True)
            if vr.verdict == CTX_MATCH and vr.has_new_cov:
                now_n = len(ctx.get_cov(True))
                gain = max(1, now_n - prev_n)
                prev_n = now_n
                corpus.append(muts)
                candidates.append((sp.name, compact_muts(muts), gain))
                if len(candidates) >= max_keep * 2:
                    break
            elif vr.verdict == CTX_MISMATCH and not recorded_mm and mismatches_out is not None:
                mismatches_out.append((addr, sp.name, compact_muts(muts)))
                recorded_mm = True

    if first:
        return [], 0, 0, total_insns

    final_fast_cov = len(ctx.get_cov(True))
    if not candidates:
        return [], len(base_pcs), final_fast_cov, total_insns

    if fast_verify:
        # C++ FastContext ALREADY verified every candidate as bit-exact CTX_MATCH and
        # strictly coverage-increasing! Keep top-gain vectors up to max_keep.
        kept: list[dict] = list(existing_vecs or [])
        for sp_name, cmuts, gain in candidates:
            if len(kept) >= max_keep:
                break
            kept.append({"sample": sp_name, "muts": cmuts, "gain": gain})
        return kept, len(base_pcs), final_fast_cov, total_insns

    # Seed seen_pcs from base samples AND any existing saved vectors (additive merge!)
    seen_pcs: set[int] = set()
    for sp in samples:
        try:
            r = run_oracle(addr, TestCase.from_sample(addr, sp.name), max_insns=max_insns)
            if not r.diffs:
                seen_pcs.update(pc for pc in r.orig_pcs if f_lo <= pc < f_hi)
        except Exception:
            pass
    kept: list[dict] = []
    if existing_vecs:
        for ev in existing_vecs:
            try:
                tc = TestCase.from_sample(addr, ev["sample"])
                apply_compact_muts(tc, ev["muts"])
                r = run_oracle(addr, tc, max_insns=max_insns)
                if not r.diffs:
                    in_fn = {pc for pc in r.orig_pcs if f_lo <= pc < f_hi}
                    gain = in_fn - seen_pcs
                    if gain:
                        seen_pcs |= gain
                        kept.append({"sample": ev["sample"], "muts": ev["muts"], "gain": len(gain)})
            except Exception:
                continue
    base_oracle_cov = len(seen_pcs)

    for sp_name, cmuts, _ in candidates:
        if len(kept) >= max_keep:
            break
        try:
            tc = TestCase.from_sample(addr, sp_name)
            apply_compact_muts(tc, cmuts)
            r = run_oracle(addr, tc, max_insns=max_insns)
            if r.diffs:
                continue
            in_fn = {pc for pc in r.orig_pcs if f_lo <= pc < f_hi}
            gain = in_fn - seen_pcs
            if gain:
                seen_pcs |= gain
                kept.append({"sample": sp_name, "muts": cmuts, "gain": len(gain)})
        except Exception:
            continue

    return kept, base_oracle_cov, len(seen_pcs), total_insns


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--addrs", default="", help="Comma-separated hex addresses")
    ap.add_argument("--kind", choices=("asm", "c", "all"), default="asm")
    ap.add_argument("--report", default="", help="Coverage report JSON path (default: work/test_report.json)")
    ap.add_argument("--out", default="", help="Output vectors JSON path (default: branch_vectors.json)")
    ap.add_argument("--fast-verify", action="store_true", help="Trust C++ FastContext bit-exact verification (100x faster)")
    ap.add_argument("--threshold", type=float, default=80.0)
    ap.add_argument("--cases", type=int, default=400)
    ap.add_argument("--max-samples", type=int, default=5)
    ap.add_argument("--max-insns", type=int, default=500_000)
    ap.add_argument("--time-cap", type=float, default=6.0)
    ap.add_argument("--max-keep", type=int, default=20)
    ap.add_argument("--seed", type=int, default=42)
    args = ap.parse_args()

    out_path = pathlib.Path(args.out) if args.out else OUT_PATH
    rpt_path = pathlib.Path(args.report) if args.report else None
    addrs = [x.strip().upper() for x in args.addrs.split(",") if x.strip()] if args.addrs else find_target_addrs(args.threshold, args.kind, rpt_path)
    print(f"Harvesting branch vectors for {len(addrs)} <{args.threshold:.0f}% {args.kind.upper()} functions...", flush=True)

    ctx = dt._get_ctx()
    assert ctx is not None, "r5900_fast.dll required for fast branch-vector harvesting"
    _, _, tpages = dt._text_blob()

    existing: dict[str, list[dict]] = {}
    if out_path.exists():
        existing = json.loads(out_path.read_text())

    total_gain = 0
    total_vecs = 0
    mismatches: list[tuple[str, str, list[list]]] = []
    t_start = time.time()
    for idx, addr in enumerate(addrs, 1):
        vecs, bcov, fcov, tot = harvest_one(
            ctx, tpages, addr,
            max_samples=args.max_samples,
            cases_per_sample=args.cases,
            max_insns=args.max_insns,
            time_cap=args.time_cap,
            max_keep=args.max_keep,
            seed=args.seed,
            existing_vecs=existing.get(addr),
            fast_verify=args.fast_verify,
            mismatches_out=mismatches,
        )
        gain = fcov - bcov
        if vecs:
            existing[addr] = vecs
            total_gain += gain
            total_vecs += len(vecs)
        bpct = 100.0 * bcov / tot if tot else 0.0
        fpct = 100.0 * fcov / tot if tot else 0.0
        if vecs or idx % 50 == 0 or idx <= 15:
            mark = f"+{gain} ({len(vecs)} vecs)" if vecs else "no gain"
            print(f"  [{idx:3d}/{len(addrs)}] {addr}: {bcov:4d}->{fcov:4d}/{tot:4d} ({bpct:5.1f}%->{fpct:5.1f}%) {mark}", flush=True)

    out_path.parent.mkdir(parents=True, exist_ok=True)
    sorted_out = {k: existing[k] for k in sorted(existing) if existing[k]}
    out_path.write_text(json.dumps(sorted_out, indent=1) + "\n")
    print(f"\nSaved {sum(len(v) for v in sorted_out.values())} vectors across {len(sorted_out)} functions "
          f"(+{total_gain} newly covered instructions in {time.time() - t_start:.1f}s) -> {out_path}")
    if mismatches:
        print(f"\nDISCOVERED {len(mismatches)} FUNCTIONS WITH MUTATED-BRANCH MISMATCHES:")
        for a, sp, mu in mismatches[:40]:
            print(f"  MISMATCH {a}/{sp}: muts={mu[:3]}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
