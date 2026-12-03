"""Round GCC EABI stack frames up to 16 bytes, and (frame_parity) up to the ORIGINAL function's frame size.

GCC's MIPS EABI only keeps $sp 8-byte aligned, but original R5900 game code saves
128-bit registers with `sq` to the stack, and `sq`/`lq` silently ignore the low four
address bits. A C frame of 8 mod 16 therefore makes every original callee corrupt
neighbouring stack slots. This pass rewrites GCC's assembly output so every frame
is a multiple of 16: the frame grows by 8 at the top, and $sp/$fp-relative offsets
that reach into the caller's frame (incoming stack arguments, offset >= old size)
move up by 8 as well.

frame_parity ([compiler] frame_parity = true): a C frame SMALLER than the original's (first
`addiu $sp,$sp,-N` of the original function) grows the same way to exactly N. Callees then run at the
original stack depth and see the same stale stack. Several game functions copy partly uninitialised stack
structs (0016C3A0 -> 0012F6D0, 001A5E20/001A6120 -> 001A0F20 -> 0016FE80), so a different depth changed
game data. Frames GCC makes larger than the original are left alone (they cannot shrink).
"""

import re

_FRAME = re.compile(r"^\s*\.frame\s+\$(sp|fp|29|30),(\d+),")
_ADJ = re.compile(r"^(\s*)(addiu|daddiu)(\s+)\$sp,\$sp,(-?\d+)\s*$")
_MEM = re.compile(r"(-?\d+)\(\$(sp|fp|29|30)\)")
_ENT = re.compile(r"^\s*\.ent\s+(\S+)")
_END = re.compile(r"^\s*\.end\s+(\S+)")
_FUNC = re.compile(r"^func_([0-9A-Fa-f]{8})$")

_orig = None          # (segments, enabled) loaded lazily from config.toml [inputs].elf


def _load_orig():
    global _orig
    if _orig is not None:
        return _orig
    segs, enabled = [], False
    try:
        from . import load_config
        cfg = load_config()
        enabled = bool(cfg.get("compiler", {}).get("frame_parity", False))
        if enabled:
            from elftools.elf.elffile import ELFFile
            with open(cfg["inputs"]["elf"], "rb") as f:
                for s in ELFFile(f).iter_segments():
                    if s.header.p_type == "PT_LOAD" and s.header.p_filesz:
                        segs.append((s.header.p_vaddr, s.data()))
    except Exception:
        segs, enabled = [], False
    _orig = (segs, enabled)
    return _orig


def orig_frame(addr: int) -> int:
    """Frame size of the original function at addr: the first `addiu $sp,$sp,-N` among its first 4 words, else 0."""
    segs, enabled = _load_orig()
    if not enabled:
        return 0
    for base, data in segs:
        if base <= addr < base + len(data) - 16:
            off = addr - base
            for k in range(4):
                w = int.from_bytes(data[off + 4 * k: off + 4 * k + 4], "little")
                if (w >> 16) == 0x27BD and (w & 0x8000):
                    return 0x10000 - (w & 0xFFFF)
            return 0
    return 0


_SAVE = re.compile(r"^\s*(sd|sw|swc1|sdc1)\s+\$(?:31|ra|1[6-9]|2[0-3]|30|fp|s[0-8]|f2[0-9]|f3[01]),(\d+)\(\$sp\)\s*$")


def spill_parity(body: list[str]) -> list[str]:
    """Original game code saves callee-saved registers with 128-bit `sq` (upper half = 0); GCC uses 64-bit `sd`,
    so the upper 8 bytes of each 16-byte slot keep stale data from deeper earlier calls. Several original
    render functions copy partly uninitialised stack matrices (00168580/0016E1B0/00160E40 via 0012D2A0) and then
    saw old floats instead of the ~0 spill words of the original (car-select carousel drawn as a solid box).
    Zero every 16-byte chunk that holds a prologue save, right after the frame is allocated."""
    adj = next((k for k, ln in enumerate(body) if _ADJ.match(ln) and int(_ADJ.match(ln).group(4)) < 0), None)
    if adj is None:
        return body
    chunks = []
    for ln in body[adj + 1: adj + 40]:
        s = ln.strip()
        if not s or s.startswith(".") or s.startswith("#"):
            continue
        m = _SAVE.match(ln)
        if m:
            c = int(m.group(2)) & ~15
            if c not in chunks:
                chunks.append(c)
            continue
        if re.match(r"^\s*(j|jal|jalr|jr|b\w*)\s", ln):   # prologue ends at the first branch/call
            break
    if not chunks:
        return body
    ind = re.match(r"^(\s*)", body[adj]).group(1) or "\t"
    return body[:adj + 1] + [f"{ind}sq\t$0,{c}($sp)" for c in sorted(chunks)] + body[adj + 1:]


def fix_asm(text: str) -> tuple[str, int]:
    out: list[str] = []
    fixed = 0
    lines = text.splitlines()
    i = 0
    while i < len(lines):
        m = _ENT.match(lines[i])
        if not m:
            out.append(lines[i]); i += 1; continue
        fname = m.group(1)
        # collect one function body
        j = i
        while j < len(lines) and not _END.match(lines[j]):
            j += 1
        body = lines[i:j + 1]
        size = None
        frame_reg = "sp"
        for ln in body:
            fm = _FRAME.match(ln)
            if fm:
                size = int(fm.group(2))
                frame_reg = "fp" if fm.group(1) in ("fp", "30") else "sp"
                break
        # With -fomit-frame-pointer GCC uses $fp ($30) as an ordinary saved register (e.g. holding a struct
        # pointer: `lwc1 $f1,144($fp)` = field 0x90). Only a function whose .frame names $fp addresses its frame
        # through it; everywhere else N($fp) must NOT be shifted.
        regs = ("sp", "29", "fp", "30") if frame_reg == "fp" else ("sp", "29")
        mem_re = re.compile(r"(-?\d+)\(\$(" + "|".join(regs) + r")\)")
        adr_re = re.compile(r"(addiu\s+\$\w+,\$(?:" + "|".join(regs) + r"),)(\d+)\s*$")
        if size is None or size == 0:
            out.extend(body); i = j + 1; continue
        new = size if size % 16 == 0 else size + (16 - size % 16)
        fm2 = _FUNC.match(fname)
        if fm2:
            of = orig_frame(int(fm2.group(1), 16))
            if of > new and of % 16 == 0:
                new = of
        if new == size:
            out.extend(spill_parity(body)); i = j + 1; continue
        delta = new - size
        res = []
        for ln in body:
            fm = _FRAME.match(ln)
            if fm:
                ln = ln.replace(f",{size},", f",{new},", 1)
            else:
                am = _ADJ.match(ln)
                if am and abs(int(am.group(4))) == size:
                    v = -new if int(am.group(4)) < 0 else new
                    ln = f"{am.group(1)}{am.group(2)}{am.group(3)}$sp,$sp,{v}"
                elif any(f"${r}" in ln for r in regs):
                    ln = mem_re.sub(lambda mm: (f"{int(mm.group(1)) + delta}(${mm.group(2)})"
                                                if int(mm.group(1)) >= size else mm.group(0)), ln)
                    # address of an incoming arg: addiu $x,$sp,K with K >= size
                    ln = adr_re.sub(lambda mm: mm.group(1) + (str(int(mm.group(2)) + delta) if int(mm.group(2)) >= size else mm.group(2)), ln)
            res.append(ln)
        out.extend(spill_parity(res))
        fixed += 1
        i = j + 1
    return "\n".join(out) + "\n", fixed
