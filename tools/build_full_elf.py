"""Compile all candidate.c files with GCC (ps2tr/compiler.py), link them into a standalone code segment at
0x00250000 with GNU ld, and generate a bootable ELF (work/SLUS_201.74.full) with 8-byte jump trampolines at the
original function entry points (0x00100008..0x001D7BB8).
"""

import argparse
import json
import re
import struct
import sys
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path

from elftools.elf.elffile import ELFFile

_REPO_ROOT = Path(__file__).resolve().parent.parent
if str(_REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(_REPO_ROOT))

from ps2tr import ROOT, binary, compiler, load_config, load_opt_levels, names

ORIG_ELF = Path(load_config()["inputs"]["elf"])
OUT_ELF = ROOT / "work" / "SLUS_201.74.full"
OBJ_DIR = ROOT / "work" / "obj"
SYM_RE = re.compile(r"^(?:func|D)_([0-9A-Fa-f]{8})$")
LINK_BASE = 0x00250000   # where the C objects are linked (--base); the bootable ELF uses 0x00250000


def compile_obj(addr: int, opt: str, deps_mtime: float = 0.0) -> tuple[int, Path | None, str]:
    a = f"{addr:08X}"
    src = names.source_path(addr)
    obj = OBJ_DIR / f"{a}.o"
    if obj.exists() and obj.stat().st_mtime >= max(src.stat().st_mtime, deps_mtime):
        return addr, obj, ""
    ok, log = compiler.compile_c(src, obj, opt, ["-DPS2_FULL_BUILD", f"-DPS2_SELF_{a}"])
    return (addr, obj, "") if ok else (addr, None, log)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--accepted-only", action="store_true", help="replace only accepted functions; keep original MIPS for all others")
    parser.add_argument("--include", default="", help="comma-separated additional function addresses for --accepted-only")
    parser.add_argument("--only-file", help="file with comma/newline-separated addresses: translate exactly these (frozen set, ignores state.json)")
    parser.add_argument("--output", help="diagnostic output filename under work/")
    parser.add_argument("--base", default="0x00250000", help="link address of the C objects (image-only: e.g. 0x0A000000)")
    parser.add_argument("--image-only", metavar="PATH",
                        help="write an interpreter image (PATH.json + PATH.segN: C code linked at --base, plus "
                             "the function map) for `difftest.py tree`, instead of the bootable ELF")
    args = parser.parse_args()
    global LINK_BASE
    LINK_BASE = int(args.base, 16)
    if LINK_BASE != 0x00250000 and not args.image_only:
        parser.error("--base other than 0x00250000 only makes sense with --image-only")

    OBJ_DIR.mkdir(parents=True, exist_ok=True)
    state_path = ROOT / "memory" / "state.json"
    st = json.loads(state_path.read_text()) if state_path.exists() else {"functions": {}}
    funcs = binary.functions()
    out_elf = OUT_ELF
    include = {int(value, 16) for value in args.include.split(",") if value.strip()}
    if include and not args.accepted_only:
        parser.error("--include requires --accepted-only")
    if args.only_file:
        only = {int(v, 16) for v in re.split(r"[,\s]+", Path(args.only_file).read_text()) if v.strip()}
        funcs = {addr: fn for addr, fn in funcs.items() if addr in only}
        out_elf = ROOT / "work" / "SLUS_201.74.only"
        print(f"Frozen-set build: {len(funcs)} translated functions; all others remain original MIPS")
    elif args.accepted_only:
        funcs = {
            addr: fn for addr, fn in funcs.items()
            if st["functions"].get(f"{addr:08X}", {}).get("status") == "accepted" or addr in include
        }
        out_elf = ROOT / "work" / "SLUS_201.74.accepted"
        print(f"Diagnostic accepted-only build: {len(funcs)} translated functions; all others remain original MIPS")
    if args.output:
        out_elf = ROOT / "work" / args.output

    # Opt level per function: from symbols/opt_levels.json (fallback to work/<ADDR>/last_diff.txt; default -O1)
    raw_opts = load_opt_levels()
    opt_map = {int(a, 16): opt for a, opt in raw_opts.items()}

    # 1. Compile all candidate.c -> .o
    deps_mtime = compiler.deps_mtime()
    compiled_objs: dict[int, Path] = {}
    compile_fails: list[tuple[int, str]] = []

    with ThreadPoolExecutor(max_workers=8) as ex:
        futs = [ex.submit(compile_obj, addr, opt_map.get(addr, "-O1"), deps_mtime) for addr in sorted(funcs)]
        for fut in as_completed(futs):
            addr, obj, err = fut.result()
            if obj is not None:
                compiled_objs[addr] = obj
            else:
                compile_fails.append((addr, err))

    print(f"Compiled objects: {len(compiled_objs)} / {len(funcs)} (failed: {len(compile_fails)})")
    for addr, err in compile_fails:
        first = next((l for l in err.splitlines() if "error" in l.lower()), err.strip()[:200])
        print(f"  COMPILE FAIL func_{addr:08X}: {first[:220]}")
    func_ranges: dict[str, tuple[int, int]] = {}

    # 2. Check defined & undefined symbols across all compiled .o files
    defined_funcs: dict[str, int] = {}
    dup_globals: list[tuple[str, str, str]] = []
    undef_abs: dict[str, int] = {}
    case_aliases: dict[str, str] = {}
    other_undefs: set[str] = set()

    for addr, obj in sorted(compiled_objs.items()):
        a_str = f"{addr:08X}"
        with obj.open("rb") as f:
            elf = ELFFile(f)
            symtab = elf.get_section_by_name(".symtab")
            for sym in symtab.iter_symbols():
                name = sym.name
                if not name:
                    continue
                shndx = sym["st_shndx"]
                bind = sym["st_info"]["bind"]
                if shndx == "SHN_UNDEF":
                    m = SYM_RE.match(name)
                    if m:
                        target_addr = int(m.group(1), 16)
                        canon = f"func_{target_addr:08X}"
                        if name.startswith("func_") and target_addr in compiled_objs:
                            if name != canon:
                                case_aliases[name] = canon
                        else:
                            undef_abs[name] = target_addr
                    elif bind != "STB_WEAK":
                        other_undefs.add(name)
                elif bind == "STB_GLOBAL" and shndx != "SHN_COMMON":
                    if name in defined_funcs:
                        dup_globals.append((name, f"{defined_funcs[name]:08X}", a_str))
                    else:
                        defined_funcs[name] = addr

    if other_undefs:
        print(f"WARNING: non-func_/D_ undefined symbols ({len(other_undefs)}):", sorted(other_undefs)[:20])
    if dup_globals:
        print(f"WARNING: duplicate global symbols ({len(dup_globals)}):", dup_globals[:20])

    # 3. Emit abs_syms.s for external D_, uncompiled func_, and lowercase func_ aliases
    abs_s = OBJ_DIR / "_abs_syms.s"
    abs_o = OBJ_DIR / "_abs_syms.o"
    lines = []
    gp_mapped = 0
    GP_BASE = compiler.GP_BASE
    for name, val in sorted(undef_abs.items()):
        if name not in defined_funcs:
            if name.startswith("D_") and (val <= 0xFFFF or val >= 0xFFFF8000):
                v16 = val & 0xFFFF
                sv = v16 - 0x10000 if v16 >= 0x8000 else v16
                val = GP_BASE + sv
                gp_mapped += 1
            lines.append(f".globl {name}\n.set {name}, 0x{val:08x}\n")
    for alias, canon in sorted(case_aliases.items()):
        if alias not in defined_funcs and canon in defined_funcs:
            lines.append(f".globl {alias}\n.set {alias}, {canon}\n")
    if gp_mapped:
        print(f"Mapped {gp_mapped} $gp-relative D_0000/FFFF symbols around 0x{GP_BASE:08X}")
    abs_s.write_text("".join(lines), "ascii")
    ok, log = compiler.assemble(abs_s, abs_o)
    if not ok:
        print("Failed to assemble _abs_syms.s:\n", log)
        sys.exit(1)

    # 4. Link all compiled .o files at 0x00250000
    ld_script = OBJ_DIR / "_full_link.ld"
    ld_script.write_text(compiler.ld_text(LINK_BASE, "func_00100008"), "ascii")

    link_rsp = OBJ_DIR / "_link.rsp"
    obj_list = [str(abs_o)] + [str(compiled_objs[a]) for a in sorted(compiled_objs)]
    link_rsp.write_text("\n".join(o.replace("\\", "/") for o in obj_list), "ascii")

    linked_elf = OBJ_DIR / ("_linked.elf" if not args.image_only else f"_linked_{LINK_BASE:08X}.elf")
    ok, log = compiler.link([f"@{link_rsp}"], linked_elf, ld_script)
    if not ok:
        print("Link failed:\n", log)
        sys.exit(1)

    print("Linked successfully ->", linked_elf)

    # Extract linked segment(s) and new function addresses
    new_func_addrs: dict[int, int] = {}
    new_segs: list[tuple[int, bytes, int]] = []  # (vaddr, file_bytes, memsz)
    text_vaddr = LINK_BASE
    text_end = LINK_BASE
    with linked_elf.open("rb") as f:
        elf = ELFFile(f)
        tsec = elf.get_section_by_name(".text")
        if tsec is not None:
            text_vaddr = tsec["sh_addr"]
            text_end = text_vaddr + tsec["sh_size"]
        for sym in elf.get_section_by_name(".symtab").iter_symbols():
            if sym.name.startswith("func_") and len(sym.name) == 13:
                try:
                    orig_a = int(sym.name[5:], 16)
                    if orig_a in compiled_objs and sym["st_value"] >= LINK_BASE:
                        new_func_addrs[orig_a] = sym["st_value"] & ~1
                        func_ranges[sym.name] = (sym["st_value"] & ~1, (sym["st_value"] & ~1) + max(4, sym["st_size"]))
                except ValueError:
                    pass
        for seg in elf.iter_segments():
            if seg["p_type"] == "PT_LOAD" and seg["p_vaddr"] >= LINK_BASE:
                new_segs.append((seg["p_vaddr"], seg.data(), seg["p_memsz"]))

    print(f"Resolved {len(new_func_addrs)} compiled functions in new segment(s):")
    max_end = LINK_BASE
    for vaddr, fdata, memsz in new_segs:
        print(f"  PT_LOAD vaddr=0x{vaddr:08X} filesz=0x{len(fdata):X} memsz=0x{memsz:X}")
        max_end = max(max_end, vaddr + memsz)
    heap_start = (max_end + 0xFFFF) & ~0xFFFF
    print(f"  New code+data ends at 0x{max_end:08X} -> SetupHeap base = 0x{heap_start:08X}")

    # 5. Build final PS2 ELF: original data + trampolines at 0x100000..0x24B010 + new segments at 0x250000+
    orig_bytes = ORIG_ELF.read_bytes()
    orig_ehdr = orig_bytes[:0x34]
    with ORIG_ELF.open("rb") as f:
        oelf = ELFFile(f)
        orig_segs = [
            (s["p_vaddr"], s.data(), s["p_memsz"], s["p_flags"])
            for s in oelf.iter_segments()
            if s["p_type"] == "PT_LOAD" and s["p_filesz"] > 0
        ]

    # Patch sbrk initial heap pointer in .data (0x001DBF64: 0x0024B010 -> heap_start)
    # so _sbrk / malloc does not overwrite compiled code/data at 0x00250000+.
    patched_orig_segs = []
    sbrk_patched = False
    for vaddr, fdata, memsz, flags in orig_segs:
        if vaddr <= 0x001DBF64 < vaddr + len(fdata):
            b = bytearray(fdata)
            off = 0x001DBF64 - vaddr
            cur = struct.unpack_from("<I", b, off)[0]
            if cur == 0x0024B010:
                struct.pack_into("<I", b, off, heap_start)
                sbrk_patched = True
            fdata = bytes(b)
        patched_orig_segs.append((vaddr, fdata, memsz, flags))
    orig_segs = patched_orig_segs
    print(f"Patched _sbrk heap ptr @ 0x001DBF64 -> 0x{heap_start:08X} (ok={sbrk_patched})")

    # Seg 0 is 0x100000..0x1EEF80 (filesz 0xEEF80, memsz 0x14B000). Insert 8-byte jump trampolines.
    base0_vaddr, base0_data, base0_memsz, base0_flags = orig_segs[0]
    seg0 = bytearray(base0_data)
    trampolines = 0
    for orig_addr, new_addr in new_func_addrs.items():
        if base0_vaddr <= orig_addr < base0_vaddr + len(seg0) - 8:
            off = orig_addr - base0_vaddr
            j_insn = 0x08000000 | ((new_addr >> 2) & 0x03FFFFFF)
            struct.pack_into("<II", seg0, off, j_insn, 0)
            trampolines += 1

    # Patch SetupHeap heap_start (0x0024B010 -> heap_start) in new func_00100008, and check the C code for
    # instructions the R5900 does not implement (64-bit mul/div, lld/scd, double-precision FPU).
    patched_segs = []
    illegal_fpu = 0
    illegal_r5900: list[int] = []
    start_new = new_func_addrs.get(0x00100008)
    for vaddr, fdata, memsz in new_segs:
        buf = bytearray(fdata)
        if vaddr < text_end and vaddr + len(buf) > text_vaddr:
            s_off = max(0, text_vaddr - vaddr)
            e_off = min(len(buf), text_end - vaddr) & ~3
            for pos in range(s_off, e_off, 4):
                w = struct.unpack_from("<I", buf, pos)[0]
                op = w >> 26
                if op == 0 and (w & 0x3F) in (0x1C, 0x1D, 0x1E, 0x1F):  # dmult/dmultu/ddiv/ddivu: not on R5900
                    illegal_r5900.append(vaddr + pos)
                elif op in (0x34, 0x3C):  # lld/scd: not on R5900
                    illegal_r5900.append(vaddr + pos)
                elif op in (0x35, 0x3D) or (op == 0x11 and ((w >> 21) & 0x1F) == 17):
                    illegal_fpu += 1
        if start_new is not None and vaddr <= start_new < vaddr + len(buf):
            off = start_new - vaddr
            # Patch lui $a0, 0x25 (0x3c040025) and addiu $a0, $a0, -0x4ff0 (0x2484b010)
            for pos in range(off, min(off + 180, len(buf) - 12), 4):
                w = struct.unpack_from("<I", buf, pos)[0]
                if w == 0x3C040025:
                    struct.pack_into("<I", buf, pos, 0x3C040000 | (heap_start >> 16))
                elif w == 0x2484B010:
                    struct.pack_into("<I", buf, pos, 0x24840000 | (heap_start & 0xFFFF))
        patched_segs.append((vaddr, bytes(buf), memsz, 7))
    if illegal_r5900:
        owners = sorted({name for a in illegal_r5900 for name, (lo, hi) in func_ranges.items() if lo <= a < hi})
        print(f"WARNING R5900-illegal 64-bit mul/div or lld/scd: {len(illegal_r5900)} insns in {owners[:40]}"
              " -> rewrite with 32-bit math or a helper (the R5900 has no dmult/ddiv)")
    if illegal_fpu:
        print(f"WARNING R5900-illegal double-precision FPU instructions (ldc1/sdc1/cop1.d): {illegal_fpu}")

    if args.image_only:  # interpreter image for difftest.py tree: the C segments + where each function is
        names: dict[str, int] = {}
        with linked_elf.open("rb") as f:
            for sym in ELFFile(f).get_section_by_name(".symtab").iter_symbols():
                if sym.name.startswith("func_") and sym["st_value"] >= LINK_BASE:
                    names[sym.name] = sym["st_value"] & ~1
        img = Path(args.image_only)
        img.parent.mkdir(parents=True, exist_ok=True)
        segs_meta = []
        for i, (vaddr, fdata, memsz, _fl) in enumerate(patched_segs):
            seg_p = img.with_name(f"{img.name}.seg{i}")
            seg_p.write_bytes(fdata)
            segs_meta.append({"vaddr": vaddr, "memsz": memsz, "file": seg_p.name})
        meta = {"base": LINK_BASE, "segs": segs_meta,
                "funcs": {f"{a:08X}": v for a, v in sorted(new_func_addrs.items())},
                "symbols": names, "built": __import__("time").time()}
        img.with_name(img.name + ".json").write_text(json.dumps(meta))
        print(f"Interpreter image written to {img}.json ({len(new_func_addrs)} C funcs at 0x{LINK_BASE:08X}+)")
        return

    all_segs = [
        (base0_vaddr, bytes(seg0), base0_memsz, 7),
        *orig_segs[1:],
        *patched_segs,
    ]

    # Emit clean ELF32 header + program headers + aligned segments
    e_phnum = len(all_segs)
    phoff = 0x34
    hdr_end = phoff + e_phnum * 32
    cur_off = (hdr_end + 0xFFF) & ~0xFFF

    phdrs = bytearray()
    body = bytearray(b"\x00" * (cur_off - hdr_end))
    load_sections = []
    for vaddr, fdata, memsz, flags in all_segs:
        phdrs += struct.pack("<IIIIIIII", 1, cur_off, vaddr, vaddr, len(fdata), memsz, flags, 0x10)
        load_sections.append((vaddr, cur_off, len(fdata), flags))
        body += fdata
        cur_off += len(fdata)
        pad = ((cur_off + 0xFFF) & ~0xFFF) - cur_off
        if pad:
            body += b"\x00" * pad
            cur_off += pad

    # PCSX2's host ELF loader consumes SHF_ALLOC sections, not just PT_LOAD
    # segments. Keep section headers so a direct `-elf` boot actually loads code.
    shstrtab = bytearray(b"\x00")
    section_names = []
    for i in range(len(load_sections)):
        section_names.append(len(shstrtab))
        shstrtab += f".load{i}".encode("ascii") + b"\x00"
    shstrtab_name = len(shstrtab)
    shstrtab += b".shstrtab\x00"
    shstrtab_off = cur_off
    body += shstrtab
    cur_off += len(shstrtab)
    pad = (-cur_off) & 3
    body += b"\x00" * pad
    cur_off += pad
    shoff = cur_off

    shdrs = bytearray(40)  # SHT_NULL
    for name, (vaddr, offset, size, flags) in zip(section_names, load_sections):
        sh_flags = ((flags & 2) >> 1) | ((flags & 4) >> 1) | ((flags & 1) << 2)
        shdrs += struct.pack("<IIIIIIIIII", name, 1, sh_flags, vaddr, offset, size, 0, 0, 0x10, 0)
    shdrs += struct.pack("<IIIIIIIIII", shstrtab_name, 3, 0, 0, shstrtab_off, len(shstrtab), 0, 0, 1, 0)
    body += shdrs

    ehdr = bytearray(orig_ehdr)
    struct.pack_into("<I", ehdr, 0x18, 0x00100008)  # e_entry
    struct.pack_into("<I", ehdr, 0x1C, phoff)       # e_phoff
    struct.pack_into("<I", ehdr, 0x20, shoff)       # e_shoff
    struct.pack_into("<HHHH", ehdr, 0x2C, e_phnum, 40, len(load_sections) + 2, len(load_sections) + 1)

    out_elf.write_bytes(bytes(ehdr) + bytes(phdrs) + bytes(body))
    print(f"Full ELF written to {out_elf} ({trampolines} trampolines -> {len(new_func_addrs)} C funcs)")


if __name__ == "__main__":
    main()
