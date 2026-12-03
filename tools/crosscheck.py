"""Cross-check the C++ fast backend against the pure-Python reference interpreter.

The C++ backend (ps2tr/r5900_fast.cpp + ps2tr/ipu_native.h) is a port of ps2tr/r5900.py, ps2tr/vu0.py and
ps2tr/ipu.py. Two independent implementations are the oracle's own safety net: run the same difftest commands
under both and the outputs must be byte-identical (timings stripped). Any difference is a bug in one of them.

  python crosscheck.py                          # 12 random functions: replay + vary (25 cases), C++ vs Python
  python crosscheck.py --n 40 --seed 7 --jobs 4
  python crosscheck.py --funcs 00104188,00107870 --ref ipu_py   # native IPU vs Python IPU (C++ core both)
  python crosscheck.py --ipu                    # only functions whose samples drive the IPU

Modes: native (default backend), ipu_py (C++ core, Python IPU via callbacks: PS2TR_IPU_PY=1),
py (pure Python: PS2TR_PY_ONLY=1). A run slower than --timeout is reported as TIMEOUT, not as a difference
(pure Python can need minutes on decoder functions). History: work/difftest/_crosscheck.json.
"""
from __future__ import annotations

import argparse
import json
import os
import random
import re
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from ps2tr import names

DT = ROOT / "work" / "difftest"
MODES = {"native": {}, "ipu_py": {"PS2TR_IPU_PY": "1"}, "py": {"PS2TR_PY_ONLY": "1"}}
_TIMING = re.compile(r"\s*\(\d+s\)\s*$")


def candidates(ipu_only: bool, rescan: bool = False) -> list[str]:
    ipu = set(ipu_functions(rescan)) if ipu_only else None
    out = []
    for d in sorted(DT.iterdir()):
        if not d.is_dir() or d.name.startswith("_") or not re.fullmatch(r"[0-9A-F]{8}", d.name):
            continue
        if not names.source_path(d.name).exists() or not any(d.glob("s*.json")):
            continue
        if ipu is not None and d.name not in ipu:
            continue
        out.append(d.name)
    return out


def ipu_functions(rescan: bool = False) -> dict[str, list[str]]:
    """Functions whose samples (first 3) make the ORIGINAL touch an IPU/DMA register: found by running each one in
    the C++ FastContext with the native IPU off, which stops with CTX_NEED_IPU at the first IPU access.
    Cached in work/difftest/_ipu_funcs.json (about a minute to rebuild)."""
    cache = DT / "_ipu_funcs.json"
    if cache.exists() and not rescan:
        return json.loads(cache.read_text())
    os.environ["PS2TR_IPU_PY"] = "1"          # FastContext reports NEED_IPU instead of running the model
    try:
        sys.path.insert(0, str(ROOT))
        from tools import difftest as D
        from ps2tr.r5900_fast import CTX_NEED_IPU
        ctx = D._get_ctx()
        if ctx is None:
            raise SystemExit("crosscheck --ipu needs the C++ backend")
        need: dict[str, list[str]] = {}
        for d in sorted(DT.iterdir()):
            if not d.is_dir() or not re.fullmatch(r"[0-9A-F]{8}", d.name):
                continue
            a = int(d.name, 16)
            for sp in sorted(d.glob("s*.json"))[:3]:
                try:
                    st, raw, spr = D._load_sample_sparse(sp)
                except Exception:
                    continue
                if not st.get("hw"):
                    continue
                ctx.load_sample_sparse(st, raw, spr)
                r, _ = ctx.vary_base(a, a, a + 4, 3_000_000, True, True)
                if r.verdict == CTX_NEED_IPU:
                    need.setdefault(d.name, []).append(sp.stem)
    finally:
        os.environ.pop("PS2TR_IPU_PY", None)
    cache.write_text(json.dumps(need, indent=1))
    return need


def run(mode: str, args: list[str], timeout: int) -> tuple[str, float]:
    env = dict(os.environ)
    env.pop("PS2TR_PY_ONLY", None)
    env.pop("PS2TR_IPU_PY", None)
    env.update(MODES[mode])
    t = time.perf_counter()
    try:
        p = subprocess.run([sys.executable, str(ROOT / "tools" / "difftest.py"), *args], cwd=ROOT, env=env,
                           capture_output=True, text=True, timeout=timeout)
        out = p.stdout + p.stderr + f"\n[exit {p.returncode}]"
    except subprocess.TimeoutExpired:
        return "TIMEOUT", time.perf_counter() - t
    return "\n".join(_TIMING.sub("", ln) for ln in out.splitlines()), time.perf_counter() - t


def check(addr: str, a) -> dict:
    jobs = [("replay", ["replay", addr])]
    if a.cases:
        jobs.append(("vary", ["vary", addr, "--cases", str(a.cases), "--seed", str(a.seed), "--max", str(a.max)]))
    res = {"addr": addr, "status": "same", "detail": [], "t": {}}
    for name, args in jobs:
        out_a, ta = run(a.mode, args, a.timeout)
        out_b, tb = run(a.ref, args, a.timeout)
        res["t"][name] = [round(ta, 2), round(tb, 2)]
        if "TIMEOUT" in (out_a, out_b):
            res["detail"].append(f"{name}: TIMEOUT ({a.mode} {ta:.0f}s, {a.ref} {tb:.0f}s)")
            if res["status"] == "same":
                res["status"] = "timeout"
            continue
        if out_a != out_b:
            la, lb = out_a.splitlines(), out_b.splitlines()
            i = next((i for i in range(min(len(la), len(lb))) if la[i] != lb[i]), min(len(la), len(lb)))
            res["status"] = "DIFFERENT"
            res["detail"].append(f"{name}: first difference at line {i + 1}:\n"
                                 f"    {a.mode}: {la[i] if i < len(la) else '<end>'}\n"
                                 f"    {a.ref}: {lb[i] if i < len(lb) else '<end>'}")
    return res


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--funcs", default="", help="ADDR,ADDR,... (default: a random subset)")
    ap.add_argument("--n", type=int, default=12, help="random functions to check")
    ap.add_argument("--seed", type=int, default=int(time.time()) % 100000, help="subset + vary seed")
    ap.add_argument("--cases", type=int, default=25, help="vary cases per sample (0 = replay only)")
    ap.add_argument("--max", type=int, default=2, help="vary base samples")
    ap.add_argument("--mode", default="native", choices=MODES)
    ap.add_argument("--ref", default="py", choices=MODES)
    ap.add_argument("--ipu", action="store_true", help="pick only functions whose samples drive the IPU")
    ap.add_argument("--rescan", action="store_true", help="rebuild the --ipu function list (new samples)")
    ap.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) // 2))
    ap.add_argument("--timeout", type=int, default=300, help="seconds per difftest run")
    a = ap.parse_args()

    if a.funcs:
        addrs = [x.strip().upper() for x in a.funcs.split(",") if x.strip()]
    else:
        pool = candidates(a.ipu, a.rescan)
        addrs = sorted(random.Random(a.seed).sample(pool, min(a.n, len(pool))))
    print(f"crosscheck {a.mode} vs {a.ref}: {len(addrs)} functions, seed {a.seed}, vary {a.cases} cases x "
          f"{a.max} samples, {a.jobs} jobs", flush=True)
    t0 = time.time()
    results = []
    with ThreadPoolExecutor(a.jobs) as ex:
        for r in ex.map(lambda x: check(x, a), addrs):
            results.append(r)
            ts = "  ".join(f"{k} {v[0]:.1f}s/{v[1]:.1f}s" for k, v in r["t"].items())
            print(f"  {r['addr']}: {r['status']:9s} {ts}", flush=True)
            for d in r["detail"]:
                print("    " + d)
    bad = [r["addr"] for r in results if r["status"] == "DIFFERENT"]
    tout = [r["addr"] for r in results if r["status"] == "timeout"]
    print(f"crosscheck: {len(results) - len(bad) - len(tout)} identical, {len(bad)} DIFFERENT {bad}, "
          f"{len(tout)} timeout {tout}  ({time.time() - t0:.0f}s)")
    hist_p = DT / "_crosscheck.json"
    try:
        hist = json.loads(hist_p.read_text()) if hist_p.exists() else []
    except Exception:
        hist = []
    hist.append({"when": time.strftime("%Y-%m-%d %H:%M:%S"), "mode": a.mode, "ref": a.ref, "seed": a.seed,
                 "cases": a.cases, "results": results})
    hist_p.write_text(json.dumps(hist[-50:], indent=1))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
