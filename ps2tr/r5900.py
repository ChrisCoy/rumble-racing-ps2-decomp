"""Small R5900 (PS2 EE core) interpreter for differential testing of translated functions.

Covers what Metrowerks code and our GCC (r5900 EABI) output use: MIPS III integer ops, 128-bit GPRs with the
full MMI set (paddub/por moves, pcpyld/pcpyud, lq/sq, pext*/ppac*, pmulth/pmfhl/pmthl/pdiv*, ...), R5900
mult/div pipelines (mult1, ...), and the single-precision COP1 FPU with the R5900 quirks (no NaN/Inf/denormals,
add/sub/mul/ACC/rsqrt ops round toward zero, div/sqrt round to NEAREST as PCSX2's default x86 recompiler).
COP2 (VU0 macro mode and vcallms) is in ps2tr/vu0.py.

Side effects are recorded so two runs (original vs translated) can be compared:
  * memory bytes written (set of addresses) -> compare final contents;
  * I/O register writes (0x10000000-0x14000000) and syscalls, in order.
"""
from __future__ import annotations

import math
import struct

from . import ipu as _ipu

M32, M64, M128 = 0xFFFFFFFF, (1 << 64) - 1, (1 << 128) - 1
RET_MAGIC = 0x0FFFFFF0          # $ra for the call under test: reaching it ends the run
IO_LO, IO_HI = 0x10000000, 0x14000000


class Unsupported(Exception):
    pass


class Budget(Exception):
    pass


def sx8(v): v &= 0xFF; return v - 0x100 if v & 0x80 else v
def sx16(v): v &= 0xFFFF; return v - 0x10000 if v & 0x8000 else v
def sx32(v): v &= M32; return v - (1 << 32) if v & 0x80000000 else v
def sx64(v): v &= M64; return v - (1 << 64) if v >> 63 else v


def lanes(v: int, bits: int) -> list[int]:
    m = (1 << bits) - 1
    return [(v >> (i * bits)) & m for i in range(128 // bits)]


def join(ls: list[int], bits: int) -> int:
    m, out = (1 << bits) - 1, 0
    for i, x in enumerate(ls):
        out |= (x & m) << (i * bits)
    return out


def sl(v, bits):  # signed lane
    return v - (1 << bits) if v >> (bits - 1) else v


# ---------------- R5900 single-precision helpers ----------------
FMAX_BITS = 0x7F7FFFFF
F_OVF = math.ldexp(1.0, 128)
F_MIN_NORM = math.ldexp(1.0, -126)


def fp_max(a: int, b: int) -> int:
    """PCSX2 fp_max: IEEE sign-magnitude max on raw 32-bit float words (no NaN/denormal quirk)."""
    sa, sb = sx32(a), sx32(b)
    return (min(sa, sb) if sa < 0 and sb < 0 else max(sa, sb)) & M32


def fp_min(a: int, b: int) -> int:
    """PCSX2 fp_min: IEEE sign-magnitude min on raw 32-bit float words."""
    sa, sb = sx32(a), sx32(b)
    return (max(sa, sb) if sa < 0 and sb < 0 else min(sa, sb)) & M32


def f_from_bits(b: int) -> float:
    b &= M32
    s, e, m = b >> 31, (b >> 23) & 0xFF, b & 0x7FFFFF
    if e == 0:
        return -0.0 if s else 0.0          # denormals read as zero
    v = math.ldexp(1.0 + m / 8388608.0, e - 127)  # e == 255 is just a big number on the R5900
    return -v if s else v


FMAX = f_from_bits(FMAX_BITS)


def f_to_bits_flags(x: float) -> tuple[int, bool, bool]:
    """Round toward zero to single precision, clamp to +-FLT_MAX, flush denormals to zero; return (bits, ovf, udf)."""
    if x != x:
        x = 0.0
    sign = 0x80000000 if math.copysign(1.0, x) < 0 else 0
    ax = abs(x)
    if ax == 0.0:
        return sign, False, False
    if ax >= F_OVF:
        return sign | FMAX_BITS, True, False
    if ax >= FMAX:
        return sign | FMAX_BITS, False, False
    if ax < F_MIN_NORM:
        return sign, False, True
    b = struct.unpack("<I", struct.pack("<f", ax))[0]
    if f_from_bits(b) > ax:  # nearest rounded up: chop one ulp
        b -= 1
    return sign | b, False, False


def f_to_bits(x: float) -> int:
    """Round toward zero to single precision, clamp to +-FLT_MAX, flush denormals to zero."""
    if x != x:
        x = 0.0
    sign = 0x80000000 if math.copysign(1.0, x) < 0 else 0
    ax = abs(x)
    if ax == 0.0:
        return sign
    if ax >= FMAX:
        return sign | FMAX_BITS
    if ax < F_MIN_NORM:
        return sign
    b = struct.unpack("<I", struct.pack("<f", ax))[0]
    if f_from_bits(b) > ax:  # nearest rounded up: chop one ulp
        b -= 1
    return sign | b


def f_to_bits_nearest(x: float) -> int:
    """Round to NEAREST single precision, clamp to +-FLT_MAX, flush denormals to zero.
    Used for EE COP1 DIV.S and SQRT.S (PCSX2 default x86 recompiler FPUDiv.Roundmode = 0).
    exact -> double -> float double rounding is innocuous for / and sqrt (53 >= 2*24+2)."""
    if x != x:
        x = 0.0
    sign = 0x80000000 if math.copysign(1.0, x) < 0 else 0
    ax = abs(x)
    if ax == 0.0:
        return sign
    if ax >= FMAX:
        return sign | FMAX_BITS
    b = struct.unpack("<I", struct.pack("<f", ax))[0]
    if (b >> 23) == 0:
        return sign
    return sign | min(b, FMAX_BITS)


def add_rz(a: float, b: float) -> float:
    """a + b as a double whose toward-zero rounding (f_to_bits) is the toward-zero rounding of the EXACT sum.
    A plain double sum rounds to nearest first: with operands of opposite sign more than ~29 binades apart (e.g.
    1000.0 + -1e-7) it lands exactly on a float while the exact sum is just inside it, and the chop then keeps the
    float instead of the one below (PCSX2 adds in single precision in chop mode and gets the one below).
    TwoSum gives the exact error of the double sum; if it points toward zero, step one double ulp toward zero."""
    s = a + b
    if s == 0.0 or s != s or s in (math.inf, -math.inf):
        return s
    bb = s - a
    err = (a - (s - bb)) + (b - bb)
    if err != 0.0 and (err < 0.0) != (s < 0.0):
        return math.nextafter(s, 0.0)
    return s


class Memory:
    """32 MB RAM (+ mirrors), 16 KB scratchpad, extra code regions, logged I/O."""

    def __init__(self, ram: bytearray, spr: bytearray | None = None, present: set[int] | None = None, fetch=None):
        """present: RAM page numbers (4 KB) holding valid data (None = all). fetch(addr, n) -> bytes loads a missing
        page on first touch (live capture from PCSX2); the pristine copies are kept in self.fetched."""
        self.ram = ram
        self.spr = spr if spr is not None else bytearray(0x4000)
        self.extra: list[tuple[int, bytearray]] = []  # (base, data) e.g. translated code
        self.written: set[int] = set()
        self.events: list[tuple] = []
        self.io: dict[int, int] = {}
        self.present = present
        self.fetch = fetch
        self.fetched: dict[int, bytes] = {}
        self.missing: set[int] = set()   # pages touched that were never captured
        self.dev = None                  # ps2tr.ipu.IPU when the sample captured the IPU/DMA registers
        self.strict_align = True         # raise Unsupported on misaligned LH/LW/LD/SH/SW/SD/LWC1/SWC1

    def _page(self, p: int):
        pg = p >> 12
        if pg in self.present:
            return
        if self.fetch is not None:
            data = self.fetch(pg << 12, 0x1000)
            self.ram[pg << 12:(pg + 1) << 12] = data
            self.fetched[pg] = bytes(data)
        else:
            self.missing.add(pg)
        self.present.add(pg)

    def add_region(self, base: int, data: bytes):
        self.extra.append((base, bytearray(data)))

    def add_shared(self, base: int, buf: bytearray):
        self.extra.append((base, buf))

    def _loc(self, a: int):
        a &= M32
        if 0x70000000 <= a < 0x70004000:
            return self.spr, a - 0x70000000, a
        for base, buf in self.extra:
            if base <= a < base + len(buf):
                return buf, a - base, a
        if 0x20000000 <= a < 0x40000000:    # uncached (0x2...) / uncached-accelerated (0x3...) RAM mirrors
            p = a & 0x0FFFFFFF
        elif a >= 0x80000000:               # kseg0/kseg1
            p = a & 0x1FFFFFFF
            for base, buf in self.extra:
                if base <= p < base + len(buf):
                    return buf, p - base, p
        else:
            p = a
        if p < 0x02000000:
            if self.present is not None:
                self._page(p)
            return self.ram, p, p
        if IO_LO <= p < IO_HI:
            return None, p, p
        return None, a, a

    def read(self, a: int, n: int) -> int:
        buf, off, key = self._loc(a)
        if buf is None:
            if IO_LO <= key < IO_HI:
                if self.dev is not None and _ipu.handles(key):
                    return self.dev.read(key, n)
                v = self.io.get(key & ~3, 0)
                if 0x10008000 <= key < 0x1000E000 and (key & 0x3FF) == 0:
                    v &= ~0x100  # Dn_CHCR.STR: DMA transfers complete instantly
                return v >> (8 * (key & 3)) & ((1 << (8 * n)) - 1)
            raise Unsupported(f"read of unmapped address {a & M32:08X}")
        if buf is self.ram and self.present is not None and n > 1 and ((off + n - 1) >> 12) != (off >> 12):
            self._page(off + n - 1)
        return int.from_bytes(buf[off:off + n], "little")

    def write(self, a: int, n: int, v: int):
        buf, off, key = self._loc(a)
        v &= (1 << (8 * n)) - 1
        if buf is None:
            if IO_LO <= key < IO_HI:
                self.events.append(("io", key, n, v))
                if self.dev is not None:
                    if _ipu.handles(key):
                        self.dev.write(key, n, v)
                        return
                    self.dev.other_dma(key, v)   # keep the model's D_STAT in step with the instant DMAs
                self.io[key & ~3] = v
                return
            raise Unsupported(f"write to unmapped address {a & M32:08X}")
        if buf is self.ram and self.present is not None and n > 1 and ((off + n - 1) >> 12) != (off >> 12):
            self._page(off + n - 1)
        buf[off:off + n] = v.to_bytes(n, "little")
        if buf is self.ram or buf is self.spr or (0x11004000 <= key < 0x11005000):
            self.written.update(range(key, key + n))

    def byte_at(self, key: int) -> int:
        buf, off, _ = self._loc(key)
        return buf[off] if buf is not None else 0


class Machine:
    def __init__(self, mem: Memory):
        self.mem = mem
        self.gpr = [0] * 32       # 128-bit each
        self.fpr = [0] * 32       # raw 32-bit
        self.hi = self.lo = 0     # 128-bit (hi1/lo1 in the upper half)
        self.fcr31 = 0
        self.acc = 0.0
        self.sa = 0
        self.hooks: dict[int, object] = {}           # addr -> callable(machine) (e.g. call logging)
        self.icount = 0
        self.pc = 0
        self.trace = None   # optional object with .add(pc), called for every executed instruction (coverage, hang ring)
        self.ops_seen: set[str] = set()
        from .vu0 import VU0
        self.vu = VU0()
        mem.add_shared(0x11000000, self.vu.micro)   # VU0 micro memory
        mem.add_shared(0x11004000, self.vu.data)    # VU0 data memory

    # ---- register helpers
    def r(self, i: int) -> int:           # lower 64, unsigned
        return self.gpr[i] & M64

    def w(self, i: int, v: int):          # write lower 64, keep upper 64
        if i:
            self.gpr[i] = (self.gpr[i] & ~M64 & M128) | (v & M64)

    def w32(self, i: int, v: int):
        self.w(i, sx32(v))

    def wq(self, i: int, v: int):
        if i:
            self.gpr[i] = v & M128

    def f(self, i: int) -> float:
        return f_from_bits(self.fpr[i])

    def setf(self, i: int, x: float):
        self.fpr[i] = f_to_bits(x)

    def chop(self, x: float) -> float:
        return f_from_bits(f_to_bits(x))

    # ---- run
    def call(self, entry: int, max_insns: int = 2_000_000):
        from . import r5900_fast
        if r5900_fast.run_fast(self, entry, max_insns):
            return
        self.gpr[31] = RET_MAGIC
        pc, npc = entry & M32, (entry + 4) & M32
        tr = self.trace
        while True:
            if pc == RET_MAGIC:
                return
            h = self.hooks.get(pc)
            if h is not None:
                h(self)
            self.icount += 1
            if self.icount > max_insns:
                raise Budget(f"instruction budget exceeded at {pc:08X}")
            ins = self.mem.read(pc, 4)
            if tr is not None:
                tr.add(pc)
            self.pc = pc
            self.nnpc = (npc + 4) & M32
            self.skip = False
            try:
                self.exec(ins, pc)
            except Unsupported as e:
                if " pc=" not in str(e):
                    raise Unsupported(f"{e} pc={pc:08X} ra={self.r(31) & M32:08X}") from None
                raise
            if self.skip:  # branch-likely not taken: nullify the delay slot
                pc, npc = (npc + 4) & M32, (npc + 8) & M32
            else:
                pc, npc = npc, self.nnpc

    def branch(self, cond: bool, off: int, likely: bool = False):
        if cond:
            self.nnpc = (self.pc + 4 + (sx16(off) << 2)) & M32
        elif likely:
            self.skip = True

    # ---- decode / execute
    def exec(self, ins: int, pc: int):
        op = ins >> 26
        rs, rt, rd = (ins >> 21) & 31, (ins >> 16) & 31, (ins >> 11) & 31
        sa, fn, imm = (ins >> 6) & 31, ins & 63, ins & 0xFFFF
        R, W = self.r, self.w
        if op == 0:
            self.special(ins, rs, rt, rd, sa, fn)
        elif op == 1:
            v = sx64(R(rs))
            if rt in (0, 2, 16, 18):
                cond = v < 0
            elif rt in (1, 3, 17, 19):
                cond = v >= 0
            elif rt == 0x18:  # mtsab
                self.sa = ((R(rs) ^ imm) & 15); return
            elif rt == 0x19:  # mtsah
                self.sa = ((R(rs) ^ imm) & 7) * 2; return
            else:
                raise Unsupported(f"regimm {rt:#x}")
            if rt >= 16:
                self.gpr[31] = (self.gpr[31] & ~M64 & M128) | ((pc + 8) & M32)
            self.branch(cond, imm, likely=rt in (2, 3, 18, 19))
        elif op in (2, 3):
            if op == 3:
                W(31, (pc + 8) & M32)
            self.nnpc = ((pc + 4) & 0xF0000000) | ((ins & 0x3FFFFFF) << 2)
        elif op in (4, 20):
            self.branch(R(rs) == R(rt), imm, op == 20)
        elif op in (5, 21):
            self.branch(R(rs) != R(rt), imm, op == 21)
        elif op in (6, 22):
            self.branch(sx64(R(rs)) <= 0, imm, op == 22)
        elif op in (7, 23):
            self.branch(sx64(R(rs)) > 0, imm, op == 23)
        elif op in (8, 9):
            self.w32(rt, R(rs) + sx16(imm))
        elif op == 10:
            W(rt, int(sx64(R(rs)) < sx16(imm)))
        elif op == 11:
            W(rt, int(R(rs) < (sx16(imm) & M64)))
        elif op == 12:
            W(rt, R(rs) & imm)
        elif op == 13:
            W(rt, R(rs) | imm)
        elif op == 14:
            W(rt, R(rs) ^ imm)
        elif op == 15:
            self.w32(rt, imm << 16)
        elif op == 16:
            self.cop0(ins, rs, rt, rd, fn)
        elif op == 17:
            self.cop1(ins, rs, rt, rd, sa, fn, imm)
        elif op == 18:
            self.cop2(ins, rs, rt, rd, sa, fn)
        elif op == 0x36:  # lqc2
            a = (R(rs) + sx16(imm)) & M32 & ~15
            self.vset(rt, 0xF, lanes(self.mem.read(a, 16), 32))
        elif op == 0x3E:  # sqc2
            a = (R(rs) + sx16(imm)) & M32 & ~15
            self.mem.write(a, 16, join(self.vf[rt], 32))
        elif op in (24, 25):
            W(rt, R(rs) + sx16(imm))
        elif op == 26:  # ldl
            a = (R(rs) + sx16(imm)) & M32
            d = self.mem.read(a & ~7, 8); sh = (7 - (a & 7)) * 8
            W(rt, (R(rt) & ((1 << sh) - 1)) | ((d << sh) & M64))
        elif op == 27:  # ldr
            a = (R(rs) + sx16(imm)) & M32
            d = self.mem.read(a & ~7, 8); sh = (a & 7) * 8
            W(rt, (R(rt) & ~(M64 >> sh) & M64) | (d >> sh))
        elif op == 28:
            self.mmi(ins, rs, rt, rd, sa, fn)
        elif op == 30:  # lq
            a = (R(rs) + sx16(imm)) & M32 & ~15
            self.wq(rt, self.mem.read(a, 16))
        elif op == 31:  # sq
            a = (R(rs) + sx16(imm)) & M32 & ~15
            self.mem.write(a, 16, self.gpr[rt])
        elif op == 32:
            W(rt, sx8(self.mem.read(R(rs) + sx16(imm), 1)))
        elif op == 33:
            a = (R(rs) + sx16(imm)) & M32
            if self.mem.strict_align and (a & 1):
                raise Unsupported(f"unaligned lh at {a:08X}")
            W(rt, sx16(self.mem.read(a, 2)))
        elif op == 34:  # lwl
            a = (R(rs) + sx16(imm)) & M32
            d = self.mem.read(a & ~3, 4); sh = (3 - (a & 3)) * 8
            self.w32(rt, (R(rt) & ((1 << sh) - 1)) | ((d << sh) & M32))
        elif op == 35:
            a = (R(rs) + sx16(imm)) & M32
            if self.mem.strict_align and (a & 3):
                raise Unsupported(f"unaligned lw at {a:08X}")
            self.w32(rt, self.mem.read(a, 4))
        elif op == 36:
            W(rt, self.mem.read(R(rs) + sx16(imm), 1))
        elif op == 37:
            a = (R(rs) + sx16(imm)) & M32
            if self.mem.strict_align and (a & 1):
                raise Unsupported(f"unaligned lhu at {a:08X}")
            W(rt, self.mem.read(a, 2))
        elif op == 38:  # lwr (PCSX2 R5900OpcodeImpl.cpp:666: shift==0 sign-extends; shift>0 preserves bits 63..32)
            a = (R(rs) + sx16(imm)) & M32
            d = self.mem.read(a & ~3, 4); sh = (a & 3) * 8
            if sh == 0:
                self.w32(rt, d)
            else:
                lo32 = (R(rt) & ~(M32 >> sh) & M32) | (d >> sh)
                W(rt, (R(rt) & ~M32) | lo32)
        elif op == 39:
            a = (R(rs) + sx16(imm)) & M32
            if self.mem.strict_align and (a & 3):
                raise Unsupported(f"unaligned lwu at {a:08X}")
            W(rt, self.mem.read(a, 4))
        elif op == 40:
            self.mem.write(R(rs) + sx16(imm), 1, R(rt))
        elif op == 41:
            a = (R(rs) + sx16(imm)) & M32
            if self.mem.strict_align and (a & 1):
                raise Unsupported(f"unaligned sh at {a:08X}")
            self.mem.write(a, 2, R(rt))
        elif op == 42:  # swl
            a = (R(rs) + sx16(imm)) & M32
            wv = self.mem.read(a & ~3, 4); sh = (3 - (a & 3)) * 8; m = M32 >> sh
            self.mem.write(a & ~3, 4, (wv & ~m) | ((R(rt) & M32) >> sh))
        elif op == 43:
            a = (R(rs) + sx16(imm)) & M32
            if self.mem.strict_align and (a & 3):
                raise Unsupported(f"unaligned sw at {a:08X}")
            self.mem.write(a, 4, R(rt))
        elif op == 44:  # sdl
            a = (R(rs) + sx16(imm)) & M32
            dv = self.mem.read(a & ~7, 8); sh = (7 - (a & 7)) * 8; m = M64 >> sh
            self.mem.write(a & ~7, 8, (dv & ~m) | (R(rt) >> sh))
        elif op == 45:  # sdr
            a = (R(rs) + sx16(imm)) & M32
            dv = self.mem.read(a & ~7, 8); sh = (a & 7) * 8; m = (M64 << sh) & M64
            self.mem.write(a & ~7, 8, (dv & ~m) | ((R(rt) << sh) & M64))
        elif op == 46:  # swr
            a = (R(rs) + sx16(imm)) & M32
            wv = self.mem.read(a & ~3, 4); sh = (a & 3) * 8; m = (M32 << sh) & M32
            self.mem.write(a & ~3, 4, (wv & ~m) | (((R(rt) & M32) << sh) & M32))
        elif op in (47, 51):  # cache, pref
            pass
        elif op == 49:
            a = (R(rs) + sx16(imm)) & M32
            if self.mem.strict_align and (a & 3):
                raise Unsupported(f"unaligned lwc1 at {a:08X}")
            self.fpr[rt] = self.mem.read(a, 4)
        elif op == 55:
            a = (R(rs) + sx16(imm)) & M32
            if self.mem.strict_align and (a & 7):
                raise Unsupported(f"unaligned ld at {a:08X}")
            W(rt, self.mem.read(a, 8))
        elif op == 57:
            a = (R(rs) + sx16(imm)) & M32
            if self.mem.strict_align and (a & 3):
                raise Unsupported(f"unaligned swc1 at {a:08X}")
            self.mem.write(a, 4, self.fpr[rt])
        elif op == 63:
            a = (R(rs) + sx16(imm)) & M32
            if self.mem.strict_align and (a & 7):
                raise Unsupported(f"unaligned sd at {a:08X}")
            self.mem.write(a, 8, R(rt))
        else:
            raise Unsupported(f"opcode {op:#x} at {pc:08X} ({ins:08X})")

    def special(self, ins, rs, rt, rd, sa, fn):
        R, W = self.r, self.w
        if fn == 0:
            self.w32(rd, (R(rt) << sa) & M32)
        elif fn == 2:
            self.w32(rd, (R(rt) & M32) >> sa)
        elif fn == 3:
            self.w32(rd, sx32(R(rt)) >> sa)
        elif fn == 4:
            self.w32(rd, (R(rt) << (R(rs) & 31)) & M32)
        elif fn == 6:
            self.w32(rd, (R(rt) & M32) >> (R(rs) & 31))
        elif fn == 7:
            self.w32(rd, sx32(R(rt)) >> (R(rs) & 31))
        elif fn == 8:  # jr
            self.nnpc = R(rs) & M32
        elif fn == 9:  # jalr
            t = R(rs) & M32
            W(rd, (self.pc + 8) & M32)
            self.nnpc = t
        elif fn == 10:  # movz
            if R(rt) == 0: W(rd, R(rs))
        elif fn == 11:  # movn
            if R(rt) != 0: W(rd, R(rs))
        elif fn == 12:  # syscall: EE kernel number in $v1
            self.mem.events.append(("syscall", sx32(R(3)), R(4) & M32, R(5) & M32, R(6) & M32, R(7) & M32))
            W(2, 0)
        elif fn == 13:
            raise Unsupported(f"break at {self.pc:08X}")
        elif fn == 15:
            pass  # sync
        elif fn == 16:
            W(rd, self.hi)
        elif fn == 17:
            self.hi = (self.hi & ~M64 & M128) | R(rs)
        elif fn == 18:
            W(rd, self.lo)
        elif fn == 19:
            self.lo = (self.lo & ~M64 & M128) | R(rs)
        elif fn == 20:
            W(rd, R(rt) << (R(rs) & 63))
        elif fn == 22:
            W(rd, R(rt) >> (R(rs) & 63))
        elif fn == 23:
            W(rd, sx64(R(rt)) >> (R(rs) & 63))
        elif fn in (24, 25):  # mult/multu (R5900: also writes rd)
            a, b = (sx32(R(rs)), sx32(R(rt))) if fn == 24 else (R(rs) & M32, R(rt) & M32)
            p = a * b
            self._setlohi(0, sx32(p), sx32(p >> 32))
            W(rd, sx32(p))
        elif fn in (26, 27):
            a, b = (sx32(R(rs)), sx32(R(rt))) if fn == 26 else (R(rs) & M32, R(rt) & M32)
            self._div(0, a, b, fn == 26)
        elif fn in (28, 29, 30, 31):
            raise Unsupported("dmult/ddiv (not an R5900 instruction)")
        elif fn in (32, 33):
            self.w32(rd, R(rs) + R(rt))
        elif fn in (34, 35):
            self.w32(rd, R(rs) - R(rt))
        elif fn == 36:
            W(rd, R(rs) & R(rt))
        elif fn == 37:
            W(rd, R(rs) | R(rt))
        elif fn == 38:
            W(rd, R(rs) ^ R(rt))
        elif fn == 39:
            W(rd, ~(R(rs) | R(rt)))
        elif fn == 40:
            W(rd, self.sa)
        elif fn == 41:
            self.sa = R(rs) & 0xF
        elif fn == 42:
            W(rd, int(sx64(R(rs)) < sx64(R(rt))))
        elif fn == 43:
            W(rd, int(R(rs) < R(rt)))
        elif fn in (44, 45):
            W(rd, R(rs) + R(rt))
        elif fn in (46, 47):
            W(rd, R(rs) - R(rt))
        elif fn == 52:  # teq
            if R(rs) == R(rt):
                raise Unsupported("teq trap")
        elif fn in (48, 49, 50, 51, 54):
            pass  # other traps: ignore
        elif fn == 56:
            W(rd, R(rt) << sa)
        elif fn == 58:
            W(rd, R(rt) >> sa)
        elif fn == 59:
            W(rd, sx64(R(rt)) >> sa)
        elif fn == 60:
            W(rd, R(rt) << (sa + 32))
        elif fn == 62:
            W(rd, R(rt) >> (sa + 32))
        elif fn == 63:
            W(rd, sx64(R(rt)) >> (sa + 32))
        else:
            raise Unsupported(f"special fn {fn:#x} at {self.pc:08X}")

    def _setlohi(self, pipe: int, lo: int, hi: int):
        if pipe == 0:
            self.lo = (self.lo & ~M64 & M128) | (lo & M64)
            self.hi = (self.hi & ~M64 & M128) | (hi & M64)
        else:
            self.lo = (self.lo & M64) | ((lo & M64) << 64)
            self.hi = (self.hi & M64) | ((hi & M64) << 64)

    def _div(self, pipe: int, a: int, b: int, signed: bool):
        if b == 0:
            q, r = (-1 if a >= 0 else 1) if signed else -1, a
        else:
            q = abs(a) // abs(b) * (1 if (a < 0) == (b < 0) else -1) if signed else a // b
            r = a - q * b
        self._setlohi(pipe, sx32(q), sx32(r))

    def cop0(self, ins, rs, rt, rd, fn):
        if rs == 0:      # mfc0: deterministic 0
            self.w(rt, 0)
        elif rs == 4:    # mtc0
            pass
        elif rs == 16 and fn in (0x38, 0x39):  # ei/di
            pass
        else:
            raise Unsupported(f"cop0 {ins:08X}")

    def cop1(self, ins, rs, rt, rd, sa, fn, imm):
        fs, ft, fd = rd, rt, sa
        if rs == 0:
            self.w32(rt, self.fpr[fs])
        elif rs == 2:
            if fs >= 16:
                self.w32(rt, (self.fcr31 & 0x0083C078) | 0x01000001)
            else:
                self.w32(rt, 0x2E30)  # FPU_REVISION (PCSX2 FPU.cpp:240)
        elif rs == 4:
            self.fpr[fs] = self.r(rt) & M32
        elif rs == 6:
            if fs == 31:
                self.fcr31 = self.r(rt) & M32
        elif rs == 8:
            c = bool(self.fcr31 & (1 << 23))
            self.branch(c if rt & 1 else not c, imm, likely=bool(rt & 2))
        elif rs == 16:
            self.fpu_s(fn, fs, ft, fd)
        elif rs == 20:
            if fn == 32:
                self.fpr[fd] = f_to_bits(float(sx32(self.fpr[fs])))
            else:
                raise Unsupported(f"cop1.w fn {fn:#x}")
        else:
            raise Unsupported(f"cop1 rs {rs:#x} ({ins:08X})")

    def _fpu_store_rz(self, x: float) -> int:
        b, ovf, udf = f_to_bits_flags(x)
        if ovf:
            self.fcr31 |= 0x00008010  # O | SO
        else:
            self.fcr31 &= ~0x00008000
            if udf:
                self.fcr31 |= 0x00004008  # U | SU
            else:
                self.fcr31 &= ~0x00004000
        return b

    def fpu_s(self, fn, fs, ft, fd):
        F, C, A = self.f, self.chop, add_rz
        # add/sub/mul/ACC/rsqrt round toward zero (PCSX2 default x86 recompiler); div/sqrt round to NEAREST.
        if fn == 0: self.fpr[fd] = self._fpu_store_rz(A(F(fs), F(ft)))
        elif fn == 1: self.fpr[fd] = self._fpu_store_rz(A(F(fs), -F(ft)))
        elif fn == 2: self.fpr[fd] = self._fpu_store_rz(F(fs) * F(ft))
        elif fn == 3:
            self.fcr31 &= ~0x00030000  # clear D | I
            if (self.fpr[ft] & 0x7F800000) == 0:  # x/0 and 0/0 (denormals read as 0)
                self.fcr31 |= 0x00020040 if (self.fpr[fs] & 0x7F800000) == 0 else 0x00010020
                self.fpr[fd] = ((self.fpr[fs] ^ self.fpr[ft]) & 0x80000000) | FMAX_BITS
            else:
                self.fpr[fd] = f_to_bits_nearest(F(fs) / F(ft))
        elif fn == 4:
            self.fcr31 &= ~0x00030000
            if self.fpr[ft] & 0x80000000:
                self.fcr31 |= 0x00020040  # I | SI
            if (self.fpr[ft] & 0x7F800000) == 0:  # sqrt(+-0) -> +0 (PCSX2 FPU.cpp:368)
                self.fpr[fd] = 0
            else:
                self.fpr[fd] = f_to_bits_nearest(math.sqrt(abs(F(ft))))
        elif fn == 5:
            self.fpr[fd] = self.fpr[fs] & 0x7FFFFFFF
            self.fcr31 &= ~0x0000C000
        elif fn == 6:
            self.fpr[fd] = self.fpr[fs]
        elif fn == 7:
            self.fpr[fd] = self.fpr[fs] ^ 0x80000000
            self.fcr31 &= ~0x0000C000
        elif fn in (12, 13, 14, 15, 36):  # round/trunc/ceil/floor.w, cvt.w (R5900 cvt.w truncates)
            x = F(fs)
            v = {12: round, 13: math.trunc, 14: math.ceil, 15: math.floor, 36: math.trunc}[fn](x)
            v = max(-(1 << 31), min((1 << 31) - 1, int(v)))
            self.fpr[fd] = v & M32
        elif fn == 22:  # rsqrt.s fd = fs / sqrt(ft): chop toward zero (PCSX2 x86/iFPU.cpp:1863 & PS2 silicon)
            self.fcr31 &= ~0x00030000
            if self.fpr[ft] & 0x80000000:
                self.fcr31 |= 0x00020040
            if (self.fpr[ft] & 0x7F800000) == 0:
                self.fcr31 |= 0x00020040 if (self.fpr[fs] & 0x7F800000) == 0 else 0x00010020
                self.fpr[fd] = (self.fpr[fs] & 0x80000000) | FMAX_BITS
            else:
                q = f_from_bits(f_to_bits(math.sqrt(abs(F(ft)))))
                self.fpr[fd] = f_to_bits(F(fs) / q)
        elif fn == 24: self.acc = f_from_bits(self._fpu_store_rz(A(F(fs), F(ft))))
        elif fn == 25: self.acc = f_from_bits(self._fpu_store_rz(A(F(fs), -F(ft))))
        elif fn == 26: self.acc = f_from_bits(self._fpu_store_rz(F(fs) * F(ft)))
        elif fn == 28: self.fpr[fd] = self._fpu_store_rz(A(self.acc, C(F(fs) * F(ft))))
        elif fn == 29: self.fpr[fd] = self._fpu_store_rz(A(self.acc, -C(F(fs) * F(ft))))
        elif fn == 30: self.acc = f_from_bits(self._fpu_store_rz(A(self.acc, C(F(fs) * F(ft)))))
        elif fn == 31: self.acc = f_from_bits(self._fpu_store_rz(A(self.acc, -C(F(fs) * F(ft)))))
        elif fn == 40:
            self.fpr[fd] = fp_max(self.fpr[fs], self.fpr[ft])
            self.fcr31 &= ~0x0000C000
        elif fn == 41:
            self.fpr[fd] = fp_min(self.fpr[fs], self.fpr[ft])
            self.fcr31 &= ~0x0000C000
        elif fn >= 48:  # c.cond.s: no NaNs on the R5900, so only the eq/lt bits matter
            a, b = F(fs), F(ft)
            res = ((fn & 2) and a == b) or ((fn & 4) and a < b)
            self.fcr31 = (self.fcr31 | (1 << 23)) if res else (self.fcr31 & ~(1 << 23))
        elif fn == 32:
            raise Unsupported("cvt.s.s")
        else:
            raise Unsupported(f"cop1.s fn {fn:#x}")

    # ---- VU0 (COP2 macro mode; vcallms runs the microprogram) -- see ps2tr/vu0.py
    @property
    def vf(self):
        return self.vu.vf

    @property
    def vi(self):
        return self.vu.vi

    @property
    def q(self):
        return self.vu.q

    @q.setter
    def q(self, v):
        self.vu.q = v
        self.vu.vi[22] = v & M32

    def vset(self, r: int, dest: int, vals: list[int]):
        self.vu.vset(r, dest, vals)

    def cop2(self, ins, rs, rt, rd, sa, fn):
        vu = self.vu
        vu.cycle += 1
        if not rs & 0x10:
            if rs == 1:    # qmfc2
                self.wq(rt, join(vu.vf[rd], 32))
            elif rs == 5:  # qmtc2
                vu.vset(rd, 0xF, lanes(self.gpr[rt], 32))
            elif rs == 2:  # cfc2 (PCSX2 VU0.cpp:140-161)
                if rd == 20:
                    self.w32(rt, vu.vi[20] & 0x7FFFFF)
                elif rd == 22:
                    self.w32(rt, vu.q)
                elif rd < 16:
                    self.w32(rt, vu.vi[rd] & 0xFFFF)
                else:
                    self.w32(rt, vu.vi[rd])
            elif rs == 6:  # ctc2 (PCSX2 VU0.cpp:163-210)
                v = self.r(rt) & M32
                if rd == 0 or rd in (17, 26, 29):  # VI0, MAC, TPC, VPU_STAT: read-only
                    pass
                elif rd == 16:  # STATUS: only sticky bits 6..11 writable
                    vu.vi[16] = (vu.vi[16] & 0x3F) | (v & 0xFC0)
                    vu.statusflag = (vu.statusflag & 0x3F) | (v & 0xFC0)
                elif rd == 18:  # CLIP
                    vu.vi[18] = vu.clipflag = v & 0xFFFFFF
                elif rd == 20:  # R
                    vu.vi[20] = (v & 0x7FFFFF) | 0x3F800000
                elif rd == 22:  # Q
                    vu.q = vu.vi[22] = v
                elif rd == 27:  # CMSAR0
                    vu.vi[27] = v & 0xFFFF
                elif rd == 28:  # FBRST
                    vu.vi[28] = v & 0x0C0C
                    if v & 2:
                        vu.reset_regs()
                elif rd < 16:
                    vu.vi[rd] = v & 0xFFFF
                else:
                    vu.vi[rd] = v
            elif rs == 8:  # bc2f/bc2t: VU0 is never "running" here (vcallms completes synchronously)
                self.branch(bool(rt & 1) is False, ins & 0xFFFF, likely=bool(rt & 2))
            else:
                raise Unsupported(f"cop2 rs {rs} ({ins:08X})")
            return
        if fn in (0x38, 0x39):  # vcallms imm15 / vcallmsr (CMSAR0)
            start = ((ins >> 6) & 0x7FFF) if fn == 0x38 else vu.vi[27]
            vu.run_micro(start)
            return
        if fn < 0x3C:
            if vu.macro_integer(fn, ins):
                return
            vu.apply(vu.upper(ins), macro=True)
            return
        op2 = (fn & 3) | (((ins >> 6) & 0x1F) << 2)
        if op2 < 0x30:
            vu.apply(vu.upper(ins), macro=True)
        elif not vu.common_lower(op2, ins, macro=True):
            raise Unsupported(f"VU0 macro op {op2:#x} at {self.pc:08X}")

    # ---- MMI
    def mmi(self, ins, rs, rt, rd, sa, fn):
        R, G = self.r, self.gpr
        if fn in (0, 1, 32, 33):  # madd/maddu/madd1/maddu1
            pipe = 1 if fn >= 32 else 0
            lo = (self.lo >> (64 * pipe)) & M32
            hi = (self.hi >> (64 * pipe)) & M32
            accv = (hi << 32) | lo
            if fn in (0, 32):
                accv = sx64(accv) + sx32(R(rs)) * sx32(R(rt))
            else:
                accv = accv + (R(rs) & M32) * (R(rt) & M32)
            self._setlohi(pipe, sx32(accv), sx32(accv >> 32))
            self.w(rd, sx32(accv))
        elif fn == 4:  # plzcw
            out = []
            for wv in lanes(R(rs), 32)[:2]:
                s = wv >> 31; n = 0
                for bit in range(30, -1, -1):
                    if (wv >> bit) & 1 == s: n += 1
                    else: break
                out.append(n)
            self.w(rd, out[0] | (out[1] << 32))
        elif fn == 8:
            self.mmi0(sa, rs, rt, rd)
        elif fn == 9:
            self.mmi2(sa, rs, rt, rd)
        elif fn == 16:
            self.w(rd, self.hi >> 64)
        elif fn == 17:
            self.hi = (self.hi & M64) | (R(rs) << 64)
        elif fn == 18:
            self.w(rd, self.lo >> 64)
        elif fn == 19:
            self.lo = (self.lo & M64) | (R(rs) << 64)
        elif fn in (24, 25):  # mult1/multu1
            a, b = (sx32(R(rs)), sx32(R(rt))) if fn == 24 else (R(rs) & M32, R(rt) & M32)
            p = a * b
            self._setlohi(1, sx32(p), sx32(p >> 32))
            self.w(rd, sx32(p))
        elif fn in (26, 27):
            a, b = (sx32(R(rs)), sx32(R(rt))) if fn == 26 else (R(rs) & M32, R(rt) & M32)
            self._div(1, a, b, fn == 26)
        elif fn == 40:
            self.mmi1(sa, rs, rt, rd)
        elif fn == 41:
            self.mmi3(sa, rs, rt, rd)
        elif fn == 48:  # pmfhl (PCSX2 MMI.cpp:151-215)
            lo, hi = lanes(self.lo, 32), lanes(self.hi, 32)
            if sa == 0:  # LW
                self.wq(rd, join([lo[0], hi[0], lo[2], hi[2]], 32))
            elif sa == 1:  # UW
                self.wq(rd, join([lo[1], hi[1], lo[3], hi[3]], 32))
            elif sa == 2:  # SLW
                out = []
                for idx in (0, 2):
                    v64 = sx64((hi[idx] << 32) | lo[idx])
                    if v64 >= 0x7FFFFFFF:
                        out.append(0x7FFFFFFF)
                    elif v64 <= -0x80000000:
                        out.append(0xFFFFFFFF80000000)
                    else:
                        out.append(sx32(lo[idx]) & M64)
                self.wq(rd, out[0] | (out[1] << 64))
            elif sa == 3:  # LH
                lo16, hi16 = lanes(self.lo, 16), lanes(self.hi, 16)
                self.wq(rd, join([lo16[0], lo16[2], hi16[0], hi16[2], lo16[4], lo16[6], hi16[4], hi16[6]], 16))
            elif sa == 4:  # SH
                def _cl16(x):
                    s = sl(x, 32)
                    return 0x7FFF if s > 0x7FFF else (0x8000 if s < -0x8000 else s & 0xFFFF)
                self.wq(rd, join([_cl16(lo[0]), _cl16(lo[1]), _cl16(hi[0]), _cl16(hi[1]),
                                  _cl16(lo[2]), _cl16(lo[3]), _cl16(hi[2]), _cl16(hi[3])], 16))
            else:
                raise Unsupported(f"pmfhl.{sa}")
        elif fn == 49:  # pmthl
            if sa == 0:
                a = lanes(G[rs], 32)
                lo, hi = lanes(self.lo, 32), lanes(self.hi, 32)
                lo[0], hi[0], lo[2], hi[2] = a[0], a[1], a[2], a[3]
                self.lo, self.hi = join(lo, 32), join(hi, 32)
        elif fn in (52, 54, 55, 60, 62, 63):  # psllh psrlh psrah psllw psrlw psraw
            bits = 16 if fn < 60 else 32
            s = sa & (bits - 1)
            ls = lanes(G[rt], bits)
            if fn in (52, 60): ls = [x << s for x in ls]
            elif fn in (54, 62): ls = [x >> s for x in ls]
            else: ls = [sl(x, bits) >> s for x in ls]
            self.wq(rd, join(ls, bits))
        else:
            raise Unsupported(f"mmi fn {fn:#x} at {self.pc:08X}")

    def _pairwise(self, rs, rt, rd, bits, op):
        a, b = lanes(self.gpr[rs], bits), lanes(self.gpr[rt], bits)
        self.wq(rd, join([op(x, y) for x, y in zip(a, b)], bits))

    def mmi0(self, s, rs, rt, rd):
        A, B = self.gpr[rs], self.gpr[rt]
        P = self._pairwise

        def sat(v, bits):
            lo, hi = -(1 << (bits - 1)), (1 << (bits - 1)) - 1
            return max(lo, min(hi, v))
        if s == 0: P(rs, rt, rd, 32, lambda x, y: x + y)
        elif s == 1: P(rs, rt, rd, 32, lambda x, y: x - y)
        elif s == 2: P(rs, rt, rd, 32, lambda x, y: M32 if sl(x, 32) > sl(y, 32) else 0)
        elif s == 3: P(rs, rt, rd, 32, lambda x, y: x if sl(x, 32) > sl(y, 32) else y)
        elif s == 4: P(rs, rt, rd, 16, lambda x, y: x + y)
        elif s == 5: P(rs, rt, rd, 16, lambda x, y: x - y)
        elif s == 6: P(rs, rt, rd, 16, lambda x, y: 0xFFFF if sl(x, 16) > sl(y, 16) else 0)
        elif s == 7: P(rs, rt, rd, 16, lambda x, y: x if sl(x, 16) > sl(y, 16) else y)
        elif s == 8: P(rs, rt, rd, 8, lambda x, y: x + y)
        elif s == 9: P(rs, rt, rd, 8, lambda x, y: x - y)
        elif s == 10: P(rs, rt, rd, 8, lambda x, y: 0xFF if sl(x, 8) > sl(y, 8) else 0)
        elif s == 16: P(rs, rt, rd, 32, lambda x, y: sat(sl(x, 32) + sl(y, 32), 32))
        elif s == 17: P(rs, rt, rd, 32, lambda x, y: sat(sl(x, 32) - sl(y, 32), 32))
        elif s == 20: P(rs, rt, rd, 16, lambda x, y: sat(sl(x, 16) + sl(y, 16), 16))
        elif s == 21: P(rs, rt, rd, 16, lambda x, y: sat(sl(x, 16) - sl(y, 16), 16))
        elif s == 24: P(rs, rt, rd, 8, lambda x, y: sat(sl(x, 8) + sl(y, 8), 8))
        elif s == 25: P(rs, rt, rd, 8, lambda x, y: sat(sl(x, 8) - sl(y, 8), 8))
        elif s in (18, 22, 26):  # pextlw/pextlh/pextlb: interleave lower halves
            bits = {18: 32, 22: 16, 26: 8}[s]
            a, b = lanes(A, bits), lanes(B, bits)
            n = len(a) // 2
            self.wq(rd, join([v for i in range(n) for v in (b[i], a[i])], bits))
        elif s in (19, 23, 27):  # ppacw/ppach/ppacb: even lanes of rt (low) and rs (high)
            bits = {19: 32, 23: 16, 27: 8}[s]
            a, b = lanes(A, bits), lanes(B, bits)
            self.wq(rd, join(b[0::2] + a[0::2], bits))
        elif s == 30:  # pext5
            ls = lanes(B, 32)
            self.wq(rd, join([((x & 0x1F) << 3) | ((x & 0x3E0) << 6) | ((x & 0x7C00) << 9) | ((x & 0x8000) << 16)
                              for x in ls], 32))
        elif s == 31:  # ppac5
            ls = lanes(B, 32)
            self.wq(rd, join([((x >> 3) & 0x1F) | ((x >> 6) & 0x3E0) | ((x >> 9) & 0x7C00) | ((x >> 16) & 0x8000)
                              for x in ls], 32))
        else:
            raise Unsupported(f"mmi0 {s}")

    def mmi1(self, s, rs, rt, rd):
        A, B = self.gpr[rs], self.gpr[rt]
        P = self._pairwise
        if s == 1: P(rt, rt, rd, 32, lambda x, y: min(abs(sl(x, 32)), 0x7FFFFFFF))
        elif s == 2: P(rs, rt, rd, 32, lambda x, y: M32 if x == y else 0)
        elif s == 3: P(rs, rt, rd, 32, lambda x, y: x if sl(x, 32) < sl(y, 32) else y)
        elif s == 4:  # padsbh: low 4 halfwords sub, high 4 halfwords add
            a, b = lanes(A, 16), lanes(B, 16)
            self.wq(rd, join([(a[i] - b[i]) for i in range(4)] + [(a[i] + b[i]) for i in range(4, 8)], 16))
        elif s == 5: P(rt, rt, rd, 16, lambda x, y: min(abs(sl(x, 16)), 0x7FFF))
        elif s == 6: P(rs, rt, rd, 16, lambda x, y: 0xFFFF if x == y else 0)
        elif s == 7: P(rs, rt, rd, 16, lambda x, y: x if sl(x, 16) < sl(y, 16) else y)
        elif s == 10: P(rs, rt, rd, 8, lambda x, y: 0xFF if x == y else 0)
        elif s == 16: P(rs, rt, rd, 32, lambda x, y: min(x + y, M32))
        elif s == 17: P(rs, rt, rd, 32, lambda x, y: max(x - y, 0))
        elif s == 20: P(rs, rt, rd, 16, lambda x, y: min(x + y, 0xFFFF))
        elif s == 21: P(rs, rt, rd, 16, lambda x, y: max(x - y, 0))
        elif s == 24: P(rs, rt, rd, 8, lambda x, y: min(x + y, 0xFF))   # paddub (Metrowerks 128-bit move with $zero)
        elif s == 25: P(rs, rt, rd, 8, lambda x, y: max(x - y, 0))
        elif s in (18, 22, 26):  # pextuw/pextuh/pextub: interleave upper halves
            bits = {18: 32, 22: 16, 26: 8}[s]
            a, b = lanes(A, bits), lanes(B, bits)
            n = len(a) // 2
            self.wq(rd, join([v for i in range(n, 2 * n) for v in (b[i], a[i])], bits))
        elif s == 27:  # qfsrv
            v = ((A << 128) | B) >> (self.sa * 8)
            self.wq(rd, v)
        else:
            raise Unsupported(f"mmi1 {s}")

    def mmi2(self, s, rs, rt, rd):
        A, B = self.gpr[rs], self.gpr[rt]
        if s == 0:  # pmaddw (PCSX2 MMI.cpp:1036-1064)
            al, bl = lanes(A, 32), lanes(B, 32)
            lo, hi = lanes(self.lo, 32), lanes(self.hi, 32)
            lo64, hi64, res = [], [], []
            for dd, ss in ((0, 0), (1, 2)):
                sa, sb = sl(al[ss], 32), sl(bl[ss], 32)
                tmp = sa * sb
                tmp2 = tmp + (sl(hi[ss], 32) << 32)
                if ss == 0 and ((sb & 0x7FFFFFFF) in (0, 0x7FFFFFFF)) and sa != sb:
                    tmp2 += 0x70000000
                q = int(tmp2 / 4294967295) if abs(tmp2) < (1 << 52) else (
                    (abs(tmp2) // 4294967295) * (-1 if tmp2 < 0 else 1))
                l_val = sx32((tmp & M32) + sl(lo[ss], 32)) & M64
                h_val = sx32(q) & M64
                lo64.append(l_val); hi64.append(h_val)
                res.append((l_val & M32) | ((h_val & M32) << 32))
            self.lo, self.hi = lo64[0] | (lo64[1] << 64), hi64[0] | (hi64[1] << 64)
            self.wq(rd, res[0] | (res[1] << 64))
        elif s in (2, 3):  # psllvw / psrlvw
            out = []
            for i in (0, 2):
                x, n = (B >> (32 * i)) & M32, ((A >> (32 * i)) & 31)
                out.append(sx32((x << n) if s == 2 else (x >> n)) & M64)
            self.wq(rd, out[0] | (out[1] << 64))
        elif s == 4:  # pmsubw (PCSX2 MMI.cpp:1084-1105)
            al, bl = lanes(A, 32), lanes(B, 32)
            lo, hi = lanes(self.lo, 32), lanes(self.hi, 32)
            lo64, hi64, res = [], [], []
            for dd, ss in ((0, 0), (1, 2)):
                tmp = sl(al[ss], 32) * sl(bl[ss], 32)
                tmp2 = (sl(hi[ss], 32) << 32) - tmp
                q = (abs(tmp2) // 4294967295) * (-1 if tmp2 < 0 else 1)
                l_val = sx32(sl(lo[ss], 32) - sx32(tmp)) & M64
                h_val = sx32(q) & M64
                lo64.append(l_val); hi64.append(h_val)
                res.append((l_val & M32) | ((h_val & M32) << 32))
            self.lo, self.hi = lo64[0] | (lo64[1] << 64), hi64[0] | (hi64[1] << 64)
            self.wq(rd, res[0] | (res[1] << 64))
        elif s == 8: self.wq(rd, self.hi)
        elif s == 9: self.wq(rd, self.lo)
        elif s == 10:  # pinth
            a, b = lanes(A, 16), lanes(B, 16)
            self.wq(rd, join([v for i in range(4) for v in (b[i], a[i + 4])], 16))
        elif s == 12:  # pmultw
            lo, hi, res = [], [], []
            for i in (0, 2):
                p = sl((A >> (32 * i)) & M32, 32) * sl((B >> (32 * i)) & M32, 32)
                lo.append(sx32(p) & M64); hi.append(sx32(p >> 32) & M64); res.append(p & M64)
            self.lo, self.hi = lo[0] | (lo[1] << 64), hi[0] | (hi[1] << 64)
            self.wq(rd, res[0] | (res[1] << 64))
        elif s == 13:  # pdivw
            for pipe, i in ((0, 0), (1, 2)):
                a = sl((A >> (32 * i)) & M32, 32)
                b = sl((B >> (32 * i)) & M32, 32)
                self._div(pipe, a, b, True)
        elif s == 14:  # pcpyld
            self.wq(rd, (B & M64) | ((A & M64) << 64))
        elif s in (16, 20, 28):  # pmaddh / pmsubh / pmulth (PCSX2 MMI.cpp:1185,1271,1373)
            a, b = [sl(x, 16) for x in lanes(A, 16)], [sl(x, 16) for x in lanes(B, 16)]
            lo, hi = lanes(self.lo, 32), lanes(self.hi, 32)
            prods = [a[i] * b[i] for i in range(8)]
            idx = [(lo, 0), (lo, 1), (hi, 0), (hi, 1), (lo, 2), (lo, 3), (hi, 2), (hi, 3)]
            for i, (arr, j) in enumerate(idx):
                if s == 28: arr[j] = prods[i] & M32
                elif s == 16: arr[j] = (arr[j] + prods[i]) & M32
                else: arr[j] = (arr[j] - prods[i]) & M32
            self.lo, self.hi = join(lo, 32), join(hi, 32)
            self.wq(rd, join([lo[0], hi[0], lo[2], hi[2]], 32))
        elif s in (17, 21):  # phmadh / phmsbh (PCSX2 MMI.cpp:1226,1311)
            a, b = [sl(x, 16) for x in lanes(A, 16)], [sl(x, 16) for x in lanes(B, 16)]
            lo, hi = [0] * 4, [0] * 4
            for arr, dd, n in ((lo, 0, 0), (hi, 0, 2), (lo, 2, 4), (hi, 2, 6)):
                p1 = a[n + 1] * b[n + 1]
                p0 = a[n] * b[n]
                arr[dd] = ((p1 + p0) if s == 17 else (p1 - p0)) & M32
                arr[dd + 1] = (p1 if s == 17 else ~p1) & M32
            self.lo, self.hi = join(lo, 32), join(hi, 32)
            self.wq(rd, join([lo[0], hi[0], lo[2], hi[2]], 32))
        elif s == 18: self.wq(rd, A & B)
        elif s == 19: self.wq(rd, A ^ B)
        elif s == 26:  # pexeh
            ls = lanes(B, 16); self.wq(rd, join([ls[2], ls[1], ls[0], ls[3], ls[6], ls[5], ls[4], ls[7]], 16))
        elif s == 27:  # prevh
            ls = lanes(B, 16); self.wq(rd, join([ls[3], ls[2], ls[1], ls[0], ls[7], ls[6], ls[5], ls[4]], 16))
        elif s == 29:  # pdivbw (PCSX2 MMI.cpp:1412-1433)
            al = lanes(A, 32)
            d16 = sl(B & 0xFFFF, 16)
            lo, hi = [], []
            for x in al:
                sx = sl(x, 32)
                if x == 0x80000000 and (B & 0xFFFF) == 0xFFFF:
                    lo.append(0x80000000); hi.append(0)
                elif d16 != 0:
                    q = abs(sx) // abs(d16) * (1 if (sx < 0) == (d16 < 0) else -1)
                    lo.append(q & M32); hi.append((sx - q * d16) & M32)
                else:
                    lo.append(1 if sx < 0 else M32); hi.append(x & M32)
            self.lo, self.hi = join(lo, 32), join(hi, 32)
        elif s == 30:  # pexew
            ls = lanes(B, 32); self.wq(rd, join([ls[2], ls[1], ls[0], ls[3]], 32))
        elif s == 31:  # prot3w
            ls = lanes(B, 32); self.wq(rd, join([ls[1], ls[2], ls[0], ls[3]], 32))
        else:
            raise Unsupported(f"mmi2 {s}")

    def mmi3(self, s, rs, rt, rd):
        A, B = self.gpr[rs], self.gpr[rt]
        if s == 0:  # pmadduw (PCSX2 MMI.cpp:1463-1477)
            al, bl = lanes(A, 32), lanes(B, 32)
            lo, hi = lanes(self.lo, 32), lanes(self.hi, 32)
            lo64, hi64, res = [], [], []
            for ss in (0, 2):
                tmpu = (((hi[ss] << 32) | lo[ss]) + al[ss] * bl[ss]) & M64
                lo64.append(sx32(tmpu) & M64); hi64.append(sx32(tmpu >> 32) & M64); res.append(tmpu)
            self.lo, self.hi = lo64[0] | (lo64[1] << 64), hi64[0] | (hi64[1] << 64)
            self.wq(rd, res[0] | (res[1] << 64))
        elif s == 3:  # psravw
            out = []
            for i in (0, 2):
                x, n = sl((B >> (32 * i)) & M32, 32), ((A >> (32 * i)) & 31)
                out.append(sx32(x >> n) & M64)
            self.wq(rd, out[0] | (out[1] << 64))
        elif s == 8: self.hi = A
        elif s == 9: self.lo = A
        elif s == 10:  # pinteh
            a, b = lanes(A, 16), lanes(B, 16)
            self.wq(rd, join([v for i in range(4) for v in (b[2 * i], a[2 * i])], 16))
        elif s == 12:  # pmultuw
            lo, hi, res = [], [], []
            for i in (0, 2):
                p = ((A >> (32 * i)) & M32) * ((B >> (32 * i)) & M32)
                lo.append(sx32(p) & M64); hi.append(sx32(p >> 32) & M64); res.append(p & M64)
            self.lo, self.hi = lo[0] | (lo[1] << 64), hi[0] | (hi[1] << 64)
            self.wq(rd, res[0] | (res[1] << 64))
        elif s == 13:  # pdivuw
            for pipe, i in ((0, 0), (1, 2)):
                a = (A >> (32 * i)) & M32
                b = (B >> (32 * i)) & M32
                self._div(pipe, a, b, False)
        elif s == 14:  # pcpyud
            self.wq(rd, (A >> 64) | ((B >> 64) << 64))
        elif s == 18: self.wq(rd, A | B)
        elif s == 19: self.wq(rd, ~(A | B))
        elif s == 26:  # pexch
            ls = lanes(B, 16); self.wq(rd, join([ls[0], ls[2], ls[1], ls[3], ls[4], ls[6], ls[5], ls[7]], 16))
        elif s == 27:  # pcpyh
            ls = lanes(B, 16); self.wq(rd, join([ls[0]] * 4 + [ls[4]] * 4, 16))
        elif s == 30:  # pexcw
            ls = lanes(B, 32); self.wq(rd, join([ls[0], ls[2], ls[1], ls[3]], 32))
        else:
            raise Unsupported(f"mmi3 {s}")
