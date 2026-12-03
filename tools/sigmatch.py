#!/usr/bin/env python
"""Cross-binary PS2 MIPS R5900 function signature database builder and matcher.

Decouples `symbols/function_map.csv` and `symbols/data_map.csv` from fixed addresses
by extracting relocatable MIPS R5900 instruction signatures (wildcarding J/JAL targets,
`$gp`-relative offsets, and `lui+lo16` RAM pointers while keeping hardware MMIO,
floating-point constants, and PC-relative branches exact), plus call-graph topology
and structural opcode fallbacks.

Usage (run with the project's venv: `.venv/Scripts/python sigmatch.py <cmd>`):
  build   [--output symbols/function_signatures.json] [--elf PATH] [--map PATH]
          Build the portable signature database from the reference ELF + maps.

  match   <target.elf> [--db symbols/function_signatures.json]
          [--functions-csv PATH] [--out-dir work/sigmatch_out]
          [--formats csv,toml,ghidra,json] [--sdk-only] [--min-fuzzy 0.85]
          [--no-fuzzy] [--gp 0xHEX]
          Match signatures against another PS2 ELF (different region/version or
          another game) and export symbol maps for PS2Recomp, Ghidra, and ps2tr.

  inspect <ADDR_OR_NAME> [--db symbols/function_signatures.json]
          Inspect a function's relocatable signature, hash, uniqueness, and callees.

  self-test [--db symbols/function_signatures.json] [--mutate N]
          Relocate and perturb the reference ELF in a temp copy (shifted code,
          shifted `$gp` offsets, shifted `lui+lo16` pointers, optional instruction
          mutations) and verify matching precision & recall.
"""
from __future__ import annotations

import argparse
import hashlib
import shutil
import struct
import sys
import tempfile
import time
from pathlib import Path

from elftools.elf.elffile import ELFFile

_REPO_ROOT = Path(__file__).resolve().parent.parent
if str(_REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(_REPO_ROOT))

from ps2tr import ROOT, load_config, names, signatures

DEFAULT_DB = names.SYMBOLS_DIR / "function_signatures.json"


def _parse_int(s: str | None) -> int | None:
    if not s:
        return None
    return int(s, 0)


def cmd_build(args: argparse.Namespace) -> int:
    t0 = time.time()
    out = Path(args.output)
    db = signatures.build_signature_db(
        elf_path=args.elf,
        function_map_path=args.map,
        data_map_path=args.data_map,
        gp_value=_parse_int(args.gp),
    )
    signatures.save_signature_db(db, out)
    src = db["source"]
    elapsed = time.time() - t0
    size_kb = out.stat().st_size / 1024.0
    print(f"Built signature DB: {out} ({size_kb:.1f} KiB) in {elapsed:.2f}s")
    print(f"  Source ELF:          {src['elf_name']} (sha256: {src['elf_sha256'][:16]}...)")
    print(f"  Functions indexed:   {src['function_count']}")
    print(f"  Unique signatures:   {src['unique_sig_count']} ({100.0 * src['unique_sig_count'] / max(1, src['function_count']):.1f}%)")
    print(f"  Colliding sig groups:{src['colliding_sig_groups']} (disambiguated via call-graph)")
    print(f"  Data symbols:        {src['data_symbol_count']}")
    return 0


def cmd_match(args: argparse.Namespace) -> int:
    t0 = time.time()
    db_path = Path(args.db)
    if not db_path.exists():
        print(f"ERROR: signature database not found: {db_path} (run `sigmatch.py build` first)", file=sys.stderr)
        return 2
    db = signatures.load_signature_db(db_path)

    res = signatures.match_database_to_elf(
        db,
        args.target_elf,
        target_functions_csv=args.functions_csv,
        sdk_only=args.sdk_only,
        min_fuzzy=args.min_fuzzy,
        enable_fuzzy=not args.no_fuzzy,
        target_gp=_parse_int(args.gp),
    )
    elapsed = time.time() - t0
    st = res.stats
    print(f"Matched {args.target_elf} in {elapsed:.2f}s:")
    print(f"  Source DB functions: {st['source_functions']}")
    print(f"  Target functions:    {st['target_functions']} ({'CSV' if args.functions_csv else 'auto-discovered from ELF'})")
    print(f"  Matched:             {st['matched']} ({100.0 * st['match_rate_source']:.1f}% of source)")
    for tier, count in sorted(st["by_tier"].items()):
        print(f"    - {tier:18s} {count}")
    print(f"  Data symbols ported: {st['data_symbols_matched']}")

    if args.out_dir:
        out_dir = Path(args.out_dir)
        out_dir.mkdir(parents=True, exist_ok=True)
        fmts = {x.strip().lower() for x in args.formats.split(",") if x.strip()}
        written = []
        if "csv" in fmts:
            p_fn = out_dir / "function_map.csv"
            signatures.export_function_map_csv(res, p_fn)
            written.append(p_fn)
            if res.data_matches:
                p_dm = out_dir / "data_map.csv"
                signatures.export_data_map_csv(res, p_dm)
                written.append(p_dm)
        if "toml" in fmts:
            p_toml = out_dir / "ps2recomp_stubs.toml"
            signatures.export_ps2recomp_toml(res, p_toml)
            written.append(p_toml)
        if "ghidra" in fmts:
            p_gh = out_dir / "ghidra_symbols.csv"
            signatures.export_ghidra_csv(res, p_gh)
            written.append(p_gh)
        if "json" in fmts:
            p_js = out_dir / "match_report.json"
            signatures.export_match_report(res, p_js)
            written.append(p_js)
        print("  Exported:")
        for p in written:
            print(f"    {p}")
    return 0


def cmd_inspect(args: argparse.Namespace) -> int:
    db = signatures.load_signature_db(args.db)
    q = args.target.strip()
    q_hex = q.lower().removeprefix("func_").removeprefix("0x")
    found = None
    for e in db["functions"]:
        if e["readable"] == q or e["original"].lower() == q.lower() or e["address"].lower().removeprefix("0x") == q_hex:
            found = e
            break
    if not found:
        print(f"Function not found in DB: {q!r}", file=sys.stderr)
        return 1

    words, masks = signatures.decode_db_words(found["words"], found["masks"])
    mf = signatures.MaskedFunc(
        start=int(found["address"], 16),
        size=found["size"],
        words=words,
        masks=masks,
        opcodes=[],
        sig_hash=found["sig_hash"],
        opcode_hash=found["opcode_hash"],
        callees=[],
        data_refs=[],
    )
    print(f"Function:     {found['readable'] or found['original']} ({found['original']} @ {found['address']})")
    print(f"Size:         {found['size']} bytes ({found['insn_count']} insns)")
    print(f"Module/Path:  {found['module']} | {found['path']}")
    print(f"sig_hash:     {found['sig_hash']} (unique_in_source={found['unique_in_source']})")
    print(f"opcode_hash:  {found['opcode_hash']}")
    print(f"Wildcards:    {len(found['masks'])} / {found['insn_count']} insns masked")
    print(f"Callees ({len(found['callees'])}): " + ", ".join(f"@{i}:{c}" for i, c in found["callees"][:12]))
    if found["data_refs"]:
        print(f"Data refs:    " + ", ".join(f"@{i}:{k}:{n}" for i, k, n in found["data_refs"][:12]))
    print(f"Pattern (first 16 insns):")
    print(f"  {mf.pattern_str(16)}")
    return 0


def _make_relocated_elf(
    src_elf: Path,
    dst_elf: Path,
    code_shift: int = 0x4000,
    gp_shift: int = 0x120,
    data_shift: int = 0x3000,
    mutate_count: int = 0,
) -> tuple[int, dict[int, int]]:
    """Create a synthetically relocated copy of `src_elf` to test cross-version matching.

    Shifts PT_LOAD vaddr by `code_shift`, rewrites all J/JAL targets by `code_shift`,
    shifts `$gp`-relative offsets by `gp_shift`, shifts paired `lui+lo16` RAM pointers
    by `data_shift`, and optionally mutates `mutate_count` functions (e.g. changing a
    non-branch constant or register) to test fuzzy matching.
    """
    raw = bytearray(src_elf.read_bytes())
    with src_elf.open("rb") as f:
        ef = ELFFile(f)
        # Elf32_Ehdr: e_entry at offset 24 (4 bytes), e_phoff at 28, e_phentsize at 42, e_phnum at 44
        e_entry = ef.header.e_entry
        e_phoff = ef.header.e_phoff
        e_phentsize = ef.header.e_phentsize
        e_phnum = ef.header.e_phnum
        segs = [(i, s.header) for i, s in enumerate(ef.iter_segments())]

    # Shift e_entry
    struct.pack_into("<I", raw, 24, (e_entry + code_shift) & 0xFFFFFFFF)

    # Shift PT_LOAD p_vaddr and p_paddr in program headers
    main_seg_off = None
    main_seg_vaddr = None
    main_seg_filesz = None
    for idx, hdr in segs:
        if hdr.p_type == "PT_LOAD":
            ph_off = e_phoff + idx * e_phentsize
            new_vaddr = (hdr.p_vaddr + code_shift) & 0xFFFFFFFF
            new_paddr = (hdr.p_paddr + code_shift) & 0xFFFFFFFF
            struct.pack_into("<II", raw, ph_off + 8, new_vaddr, new_paddr)
            if main_seg_off is None and hdr.p_filesz > 0:
                main_seg_off = hdr.p_offset
                main_seg_vaddr = hdr.p_vaddr
                main_seg_filesz = hdr.p_filesz

    assert main_seg_off is not None and main_seg_vaddr is not None and main_seg_filesz is not None

    # Rewrite instructions in every known function of the reference ELF
    fmap_rows = names.read_rows(names.FUNCTION_MAP)
    addr_map: dict[int, int] = {}
    mutated = 0
    for r in fmap_rows:
        old_addr = int(r["address"], 16)
        size = int(r["size"])
        new_addr = old_addr + code_shift
        addr_map[old_addr] = new_addr
        file_off = main_seg_off + (old_addr - main_seg_vaddr)
        if file_off < main_seg_off or file_off + size > main_seg_off + main_seg_filesz:
            continue

        n = size // 4
        insns = [struct.unpack_from("<I", raw, file_off + 4 * i)[0] for i in range(n)]
        pending_lui: dict[int, tuple[int, int]] = {}
        lui_patched: set[int] = set()

        for i, w in enumerate(insns):
            pc = old_addr + 4 * i
            op = (w >> 26) & 0x3F
            rs = (w >> 21) & 0x1F
            rt = (w >> 16) & 0x1F
            imm = w & 0xFFFF
            simm = signatures._sx16(imm)

            if op in (2, 3):  # J / JAL
                tgt = ((pc + 4) & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
                new_tgt = tgt + code_shift
                insns[i] = (w & 0xFC000000) | ((new_tgt >> 2) & 0x03FFFFFF)
                if op == 3:
                    for reg in signatures._CALLER_SAVED_GPRS:
                        pending_lui.pop(reg, None)
            elif rs == 28 and op in signatures._SIGNED_OFFSET_OPS:  # $gp-relative
                new_simm = simm + gp_shift
                if -0x8000 <= new_simm <= 0x7FFF:
                    insns[i] = (w & 0xFFFF0000) | (new_simm & 0xFFFF)
                wr = signatures._written_gpr(w)
                if wr is not None:
                    pending_lui.pop(wr, None)
            elif op == 15 and rs == 0 and rt != 0:  # LUI
                if signatures._hi16_in_ram_ranges(imm, signatures.DEFAULT_RAM_RANGES):
                    pending_lui[rt] = (i, imm)
                else:
                    pending_lui.pop(rt, None)
            elif rs in pending_lui and (op in signatures._SIGNED_OFFSET_OPS or op == 13):
                lui_idx, hi16 = pending_lui[rs]
                if op == 13:
                    old_ptr = ((hi16 << 16) | imm) & 0xFFFFFFFF
                    if signatures._in_ram_ranges(old_ptr, signatures.DEFAULT_RAM_RANGES):
                        new_ptr = old_ptr + data_shift
                        if lui_idx not in lui_patched:
                            insns[lui_idx] = (insns[lui_idx] & 0xFFFF0000) | ((new_ptr >> 16) & 0xFFFF)
                            lui_patched.add(lui_idx)
                        insns[i] = (w & 0xFFFF0000) | (new_ptr & 0xFFFF)
                else:
                    old_ptr = ((hi16 << 16) + simm) & 0xFFFFFFFF
                    if signatures._in_ram_ranges(old_ptr, signatures.DEFAULT_RAM_RANGES):
                        new_ptr = old_ptr + data_shift
                        new_lo = signatures._sx16(new_ptr & 0xFFFF)
                        new_hi = ((new_ptr - new_lo) >> 16) & 0xFFFF
                        if lui_idx not in lui_patched:
                            insns[lui_idx] = (insns[lui_idx] & 0xFFFF0000) | new_hi
                            lui_patched.add(lui_idx)
                        insns[i] = (w & 0xFFFF0000) | (new_lo & 0xFFFF)
                wr = signatures._written_gpr(w)
                if wr is not None:
                    pending_lui.pop(wr, None)
            else:
                wr = signatures._written_gpr(w)
                if wr is not None:
                    pending_lui.pop(wr, None)

        # Optionally mutate 1 non-control instruction in a few medium/large functions
        if mutated < mutate_count and n >= 20:
            # Flip an immediate bit in an addiu $t*, ... or replace one insn with nop
            for j in range(4, n - 4):
                op = (insns[j] >> 26) & 0x3F
                rs = (insns[j] >> 21) & 0x1F
                if op == 9 and rs != 29 and rs != 28:  # addiu (not sp, not gp)
                    insns[j] ^= 0x0001
                    mutated += 1
                    break

        for i, w in enumerate(insns):
            struct.pack_into("<I", raw, file_off + 4 * i, w)

    dst_elf.write_bytes(raw)
    return code_shift, addr_map


def cmd_self_test(args: argparse.Namespace) -> int:
    cfg = load_config()
    src_elf = Path(cfg["inputs"]["elf"])
    db_path = Path(args.db)
    db = signatures.load_signature_db(db_path) if db_path.exists() else signatures.build_signature_db()

    with tempfile.TemporaryDirectory(prefix="ps2tr_sigmatch_") as td:
        td_p = Path(td)
        rel_elf = td_p / "relocated.elf"
        rel_csv = td_p / "relocated_funcs.csv"
        code_shift, addr_map = _make_relocated_elf(
            src_elf, rel_elf, code_shift=0x4000, gp_shift=0x120, data_shift=0x3000, mutate_count=args.mutate
        )

        # Build shifted target CSV (ground truth)
        fmap_rows = names.read_rows(names.FUNCTION_MAP)
        lines = ["Name,Start,End,Size"]
        expected: dict[str, int] = {}
        for r in fmap_rows:
            old_a = int(r["address"], 16)
            sz = int(r["size"])
            new_a = old_a + code_shift
            lines.append(f"FUN_{new_a:08X},0x{new_a:08X},0x{new_a + sz:08X},{sz}")
            expected[(r.get("readable") or r["original"]).strip()] = new_a
        rel_csv.write_text("\n".join(lines) + "\n", encoding="utf-8")

        t0 = time.time()
        res = signatures.match_database_to_elf(
            db, rel_elf, target_functions_csv=rel_csv, target_gp=0x1F16F0 + 0x3000 - 0x120
        )
        elapsed = time.time() - t0

        correct = sum(1 for m in res.matches if expected.get(m.src_name) == m.dst_address)
        wrong = [m for m in res.matches if expected.get(m.src_name) != m.dst_address]
        prec = 100.0 * correct / max(1, len(res.matches))
        rec = 100.0 * correct / max(1, len(expected))
        print(f"Relocation self-test (shift=+0x{code_shift:X}, gp=+0x120, data=+0x3000, mutated={args.mutate}) in {elapsed:.2f}s:")
        print(f"  Matched:   {len(res.matches)} / {len(expected)} ({rec:.2f}% recall)")
        print(f"  Correct:   {correct} / {len(res.matches)} ({prec:.2f}% precision)")
        print(f"  Wrong:     {len(wrong)}")
        print(f"  By tier:   {res.stats['by_tier']}")
        print(f"  Data port: {res.stats['data_symbols_matched']} globals")
        if wrong:
            print("  First 10 mismatches:")
            for m in wrong[:10]:
                print(f"    {m.src_name}: got 0x{m.dst_address:08X}, expected 0x{expected[m.src_name]:08X} ({m.tier}, {m.score:.2f})")
        return 0 if prec >= 99.0 and rec >= 95.0 else 1


def main() -> int:
    ap = argparse.ArgumentParser(description="Relocatable PS2 MIPS R5900 function signature builder & matcher")
    sub = ap.add_subparsers(dest="cmd", required=True)

    p_build = sub.add_parser("build", help="Build portable signature database from reference ELF + maps")
    p_build.add_argument("--output", default=str(DEFAULT_DB), help="Output JSON path (default: symbols/function_signatures.json)")
    p_build.add_argument("--elf", default=None, help="Override reference ELF path")
    p_build.add_argument("--map", default=None, help="Override function_map.csv path")
    p_build.add_argument("--data-map", default=None, help="Override data_map.csv path")
    p_build.add_argument("--gp", default=None, help="Override $gp value (hex, e.g. 0x1F16F0)")
    p_build.set_defaults(func=cmd_build)

    p_match = sub.add_parser("match", help="Match signature DB against a target PS2 ELF")
    p_match.add_argument("target_elf", help="Target PS2 ELF binary")
    p_match.add_argument("--db", default=str(DEFAULT_DB), help="Signature DB JSON path")
    p_match.add_argument("--functions-csv", default=None, help="Optional target functions CSV (Ghidra or function_map)")
    p_match.add_argument("--out-dir", default=None, help="Directory to write exported symbol files")
    p_match.add_argument("--formats", default="csv,toml,ghidra,json", help="Comma-separated export formats")
    p_match.add_argument("--sdk-only", action="store_true", help="Only match PS2 SDK / runtime functions (ideal for other games)")
    p_match.add_argument("--min-fuzzy", type=float, default=0.85, help="Minimum fuzzy similarity score (default: 0.85)")
    p_match.add_argument("--no-fuzzy", action="store_true", help="Disable Stage 3 fuzzy matching (exact + call-graph only)")
    p_match.add_argument("--gp", default=None, help="Target ELF $gp value (hex) for absolute data_map address porting")
    p_match.set_defaults(func=cmd_match)

    p_insp = sub.add_parser("inspect", help="Inspect a function's relocatable signature")
    p_insp.add_argument("target", help="Address (0x001000C0 / 001000C0), func_XXXXXXXX, or readable name")
    p_insp.add_argument("--db", default=str(DEFAULT_DB), help="Signature DB JSON path")
    p_insp.set_defaults(func=cmd_inspect)

    p_st = sub.add_parser("self-test", help="Run synthetic relocation & perturbation benchmark on reference ELF")
    p_st.add_argument("--db", default=str(DEFAULT_DB), help="Signature DB JSON path")
    p_st.add_argument("--mutate", type=int, default=15, help="Number of functions to perturb with an instruction mutation")
    p_st.set_defaults(func=cmd_self_test)

    args = ap.parse_args()
    return args.func(args)


if __name__ == "__main__":
    sys.exit(main())
