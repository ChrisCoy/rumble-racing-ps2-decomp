"""Standalone post-build overlay injector for the Rumble Racing Debug Sandbox Mod.

Compiles mods/debug_sandbox/debug_mod.c to isolated high EE RAM (0x01F40000) and
produces work/SLUS_201.74.modded WITHOUT modifying SLUS_201.74, SLUS_201.74.full,
src_c/, or any work/<ADDR>/ files.

Usage:
    .\\.venv\\Scripts\\python mods/debug_sandbox/inject_mod.py
    .\\.venv\\Scripts\\python mods/debug_sandbox/inject_mod.py --input work/SLUS_201.74.full --output work/SLUS_201.74.full.modded
"""

import argparse
import struct
import subprocess
import sys
from pathlib import Path

from elftools.elf.elffile import ELFFile

REPO_ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO_ROOT))
from ps2tr import gcc_stack, load_config  # noqa: E402

MOD_DIR = Path(__file__).resolve().parent
_CFG = load_config()  # config.toml is the single source of truth for toolchain + input ELF
GCC = Path(_CFG["compiler"]["gcc"])
LD = GCC.with_name(GCC.name.replace("-gcc", "-ld"))

DEFAULT_INPUT = Path(_CFG["inputs"]["elf"])
DEFAULT_OUTPUT = REPO_ROOT / "work" / "SLUS_201.74.modded"

MOD_BASE = 0x01F40000

# 1-instruction JAL hook sites: (caller_entry, orig_site, orig_target, max_c_span, hook_name)
# Automatically handles BOTH original retail SLUS_201.74 AND C-translated work/SLUS_201.74.full
# by following entry jump trampolines (j 0x002XXXXX) when present!
HOOKS = [
    (0x00168090, 0x001680B0, 0x001D0100, 0x100, "mod_boot_hook"),                # Boot: skip MC dialog -> Sandbox
    (0x001898F0, 0x00189D24, 0x00189190, 0x450, "mod_frontend_screen100_hook"),  # 1P/2P Screen 100 end
    (0x001670A0, 0x001674E0, 0x00166110, 0x620, "mod_race_update_hook"),         # Race per-frame update
    (0x001670A0, 0x001674E8, 0x00166480, 0x620, "mod_race_render_hook"),         # Race per-frame render
    (0x001670A0, 0x001671B0, 0x0017B500, 0x620, "mod_sandbox_init_hook"),        # Custom Map GrIn + Spline + Objects
    (0x00166480, 0x00166828, 0x0016F6C0, 0x850, "mod_sandbox_render_world_hook"),# Custom Map 3D Z-buffered Renderer
    (0x00181390, 0x00181488, 0x00180C00, 0x200, "mod_pickup_collect_hook"),      # Dedicated Power-Up Cubes (0..11)
]


def run_tool(cmd: list[str], label: str) -> None:
    res = subprocess.run(cmd, capture_output=True, text=True)
    if res.returncode != 0:
        print(f"ERROR in {label}:\n{res.stdout}\n{res.stderr}", file=sys.stderr)
        sys.exit(res.returncode)


def compile_mod() -> tuple[dict[str, int], list[tuple[int, bytes, int, int]]]:
    build_dir = MOD_DIR / "build"
    build_dir.mkdir(parents=True, exist_ok=True)
    src_c = MOD_DIR / "debug_mod.c"
    asm_s = build_dir / "debug_mod.s"
    obj_o = build_dir / "debug_mod.o"
    mod_elf = build_dir / "debug_mod.elf"

    # 1. Compile C -> assembly with -G 0 (never touch game's $gp) and single-float
    run_tool([
        str(GCC),
        "-march=r5900", "-mabi=eabi", "-mlong32", "-msingle-float",
        "-mno-abicalls", "-fno-pic", "-G", "0", "-O2", "-fno-builtin", "-ffreestanding",
        "-Wall", "-Wextra", "-Wno-unused-parameter",
        "-S", str(src_c), "-o", str(asm_s),
    ], "gcc -S")

    # 2. Enforce 16-byte stack frames so calling game functions using sq/lq is 100% safe
    s_text = asm_s.read_text("utf-8")
    fixed_s, _ = gcc_stack.fix_asm(s_text)
    asm_s.write_text(fixed_s, "utf-8")

    # 3. Assemble -> .o
    run_tool([
        str(GCC),
        "-march=r5900", "-mabi=eabi", "-mlong32", "-msingle-float",
        "-mno-abicalls", "-fno-pic", "-G", "0", "-c", str(asm_s), "-o", str(obj_o),
    ], "gcc -c")

    # 4. Link at MOD_BASE (0x01F40000)
    run_tool([
        str(LD), "-T", str(MOD_DIR / "mod.ld"),
        "-o", str(mod_elf), str(obj_o),
    ], "ld")

    # 5. Extract exported hook symbol addresses & loadable segments + verify no illegal R5900 ops
    syms: dict[str, int] = {}
    segs: list[tuple[int, bytes, int, int]] = []
    with mod_elf.open("rb") as f:
        elf = ELFFile(f)
        symtab = elf.get_section_by_name(".symtab")
        for sym in symtab.iter_symbols():
            if sym.name and sym["st_value"] >= MOD_BASE:
                syms[sym.name] = sym["st_value"] & ~1
        for seg in elf.iter_segments():
            h = seg.header
            if h.p_type == "PT_LOAD" and h.p_memsz > 0:
                fdata = seg.data()
                # Pad BSS inside fdata so PCSX2 zeroes our mod BSS cleanly on load!
                if h.p_memsz > len(fdata):
                    fdata = fdata + b"\x00" * (h.p_memsz - len(fdata))
                segs.append((h.p_vaddr, fdata, h.p_memsz, 7))
        # Check for R5900-illegal instructions in .text section ONLY (avoids false positives in .rodata strings)
        text_sec = elf.get_section_by_name(".text")
        if text_sec is not None:
            tdata = text_sec.data()
            tbase = text_sec["sh_addr"]
            for pos in range(0, len(tdata) & ~3, 4):
                w = struct.unpack_from("<I", tdata, pos)[0]
                op = w >> 26
                if (op == 0 and (w & 0x3F) in (0x1C, 0x1D, 0x1E, 0x1F)) or op in (0x34, 0x3C):
                    print(f"WARNING: R5900-illegal op at 0x{tbase + pos:08X}: 0x{w:08X}")
                elif op in (0x35, 0x3D) or (op == 0x11 and ((w >> 21) & 0x1F) == 17):
                    print(f"WARNING: double-precision FPU op at 0x{tbase + pos:08X}: 0x{w:08X}")

    return syms, segs


def encode_jal(target: int) -> int:
    return 0x0C000000 | ((target >> 2) & 0x03FFFFFF)


def inject(input_elf: Path, output_elf: Path) -> None:
    syms, mod_segs = compile_mod()
    for _, _, _, _, name in HOOKS:
        if name not in syms:
            print(f"ERROR: hook symbol {name} not found in compiled mod!", file=sys.stderr)
            sys.exit(1)

    raw_in = input_elf.read_bytes()
    orig_ehdr = raw_in[:0x34]
    orig_segs: list[tuple[int, bytearray, int, int]] = []
    with input_elf.open("rb") as f:
        elf = ELFFile(f)
        for seg in elf.iter_segments():
            h = seg.header
            if h.p_type == "PT_LOAD" and h.p_memsz > 0:
                orig_segs.append((h.p_vaddr, bytearray(seg.data()), h.p_memsz, h.p_flags))

    def read_word(vaddr: int) -> int | None:
        for base, buf, _memsz, _fl in orig_segs:
            if base <= vaddr < base + len(buf) - 3:
                return struct.unpack_from("<I", buf, vaddr - base)[0]
        return None

    def follow_tramp(vaddr: int) -> int | None:
        w = read_word(vaddr)
        if w is not None and (w >> 26) == 2:  # MIPS j <target>
            return ((w & 0x03FFFFFF) << 2) | (vaddr & 0xF0000000)
        return None

    def patch_word(vaddr: int, expected: int | None, new_word: int, desc: str) -> None:
        for base, buf, _memsz, _fl in orig_segs:
            if base <= vaddr < base + len(buf) - 3:
                off = vaddr - base
                cur = struct.unpack_from("<I", buf, off)[0]
                if expected is not None and cur != expected:
                    print(f"ERROR: mismatch at 0x{vaddr:08X} ({desc}): got 0x{cur:08X}, expected 0x{expected:08X}",
                          file=sys.stderr)
                    sys.exit(1)
                struct.pack_into("<I", buf, off, new_word)
                print(f"  patched 0x{vaddr:08X}: 0x{cur:08X} -> 0x{new_word:08X}  ({desc})")
                return
        print(f"ERROR: address 0x{vaddr:08X} not in any loadable segment!", file=sys.stderr)
        sys.exit(1)

    print(f"Injecting Debug Sandbox Mod into {input_elf.name} -> {output_elf}:")
    # 1. Cap SetupHeap size in _start (follows 0x00100008 trampoline on C-translated ELF!)
    #    so heap ends cleanly below MOD_BASE (0x01F40000) regardless of heap_start!
    heap_start = read_word(0x001DBF64) or 0x0024B010
    heap_cap = (0x01F30000 - heap_start) & ~0xFFFF
    start_va = follow_tramp(0x00100008) or 0x00100008
    hi_site = lo_site = None
    for off in range(0, 0x90, 4):
        va = start_va + off
        if read_word(va) == 0x2403003D and read_word(va + 4) == 0x0000000C:  # SetupHeap syscall
            for back in range(4, 24, 4):
                bw = read_word(va - back)
                if bw == 0x3C050000:
                    hi_site = va - back
                elif bw == 0x24A5FFFF:
                    lo_site = va - back
            break
    if hi_site is None or lo_site is None:
        print(f"ERROR: could not find SetupHeap ($a1=-1) in _start @ 0x{start_va:08X}!", file=sys.stderr)
        sys.exit(1)
    patch_word(hi_site, 0x3C050000, 0x3C050000 | (heap_cap >> 16),
               f"SetupHeap cap hi (heap_start=0x{heap_start:08X}, cap=0x{heap_cap:08X})")
    patch_word(lo_site, 0x24A5FFFF, 0x24A50000,
               f"SetupHeap cap lo (heap_end=0x{heap_start + heap_cap:08X})")

    # 2. Patch all 7 JAL hook sites (auto-follows C trampolines on SLUS_201.74.full!)
    for caller_entry, orig_site, orig_target, max_c_span, hook_name in HOOKS:
        hook_addr = syms[hook_name]
        c_caller = follow_tramp(caller_entry)
        if c_caller is None:
            # Original retail MIPS function
            patch_word(orig_site, encode_jal(orig_target), encode_jal(hook_addr),
                       f"jal 0x{orig_target:08X} -> {hook_name} (0x{hook_addr:08X})")
        else:
            # C-translated function: locate unique jal to orig_target or its C trampoline target
            c_target = follow_tramp(orig_target)
            valid_jals = {encode_jal(orig_target)}
            if c_target is not None:
                valid_jals.add(encode_jal(c_target))
            hits = []
            for off in range(0, max_c_span, 4):
                va = c_caller + off
                w = read_word(va)
                if w in valid_jals:
                    hits.append((va, w))
            if len(hits) != 1:
                print(f"ERROR: expected 1 JAL for {hook_name} in C caller 0x{c_caller:08X} (+0x{max_c_span:X}), found {len(hits)}: {[(hex(a), hex(w)) for a,w in hits]}",
                      file=sys.stderr)
                sys.exit(1)
            hit_va, hit_w = hits[0]
            hit_tgt = ((hit_w & 0x03FFFFFF) << 2) | (hit_va & 0xF0000000)
            patch_word(hit_va, hit_w, encode_jal(hook_addr),
                       f"[C] jal 0x{hit_tgt:08X} -> {hook_name} (0x{hook_addr:08X})")

    # 3. Emit PCSX2-compatible ELF32 with PT_LOAD + SHF_ALLOC section headers
    all_segs = [
        *[(v, bytes(b), m, fl) for v, b, m, fl in orig_segs],
        *mod_segs,
    ]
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
    struct.pack_into("<I", ehdr, 0x1C, phoff)
    struct.pack_into("<I", ehdr, 0x20, shoff)
    struct.pack_into("<HHHH", ehdr, 0x2C, e_phnum, 40, len(load_sections) + 2, len(load_sections) + 1)

    output_elf.parent.mkdir(parents=True, exist_ok=True)
    output_elf.write_bytes(bytes(ehdr) + bytes(phdrs) + bytes(body))
    mod_sz = sum(m for _, _, m, _ in mod_segs)
    print(f"OK: wrote {output_elf} (mod overlay @ 0x{MOD_BASE:08X}, size={mod_sz} bytes)")


def main() -> None:
    p = argparse.ArgumentParser()
    p.add_argument("--input", type=Path, default=DEFAULT_INPUT)
    p.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    args = p.parse_args()
    inject(args.input, args.output)


if __name__ == "__main__":
    main()
