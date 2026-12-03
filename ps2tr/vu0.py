"""VU0 for the R5900 interpreter: macro mode (COP2 instructions issued by the EE) and micro mode (vcallms).

Registers: 32 VF (4 x raw f32 words: x,y,z,w; VF0 = 0,0,0,1), 16 VI (16-bit) + control regs (vi[16..31]:
16 status, 17 MAC, 18 clip, 20 R, 21 I, 22 Q, 27 CMSAR0), ACC. Memory: 4 KB micro memory (EE 0x11000000) and
4 KB data memory (EE 0x11004000).

Matches PCSX2 VU0 semantics:
  * All VU0 FP arithmetic chops toward zero, flushes denormals to zero, clamps overflow to +-FLT_MAX.
  * VMAX/VMINI/VABS/VITOF/VFTOI do NOT modify MAC or Status flags; VMAX/VMINI use sign-magnitude fp_max/fp_min.
  * VDIV/VSQRT/VRSQRT update Q and Status D/I flags with +-0x7F7FFFFF on div-by-zero; VRSQRT chops sqrtf first.
  * Micro mode models the 4-cycle FMAC pipeline (RAW VF stalls + 4-cycle MAC/Status/Clip flag latency),
    the 7/7/13-cycle FDIV pipeline (Q + D/I latency + WAITQ/FDIV stalls), the 1-cycle VI_BACKUP integer
    branch hazard, upper-wins write conflicts, 4 KB data wrap (& 0xFF), and 4 KB micro PC wrap (& 0x1FF).
  * Macro mode (COP2) applies FMAC/CLIP/FDIV results and flags synchronously (matching PCSX2 VUops.cpp).
"""
from __future__ import annotations

import math

from .r5900 import (
    FMAX_BITS, M32, Unsupported, add_rz as _add, f_from_bits, f_to_bits, f_to_bits_flags,
    fp_max, fp_min, join, lanes, sl, sx16, sx32,
)

F, B, BF = f_from_bits, f_to_bits, f_to_bits_flags

_FMAC_PIPE = 1
_FDIV_PIPE = 2
_BRANCH_PIPE = 3

_FLAG_STATUS = 1 << 16
_FLAG_MAC = 1 << 17
_FLAG_CLIP = 1 << 18


def _ch(x: float) -> float:
    return F(B(x))


def _ftoi(bits: int, sc: int) -> int:
    """PCSX2 floatToInt<sc>: scale by 2^sc in f32, saturate >= 2^31 to INT32_MIN/INT32_MAX, else trunc."""
    v = F(bits)
    if sc:
        u = B(v * (1 << sc))
        v = F(u)
    else:
        u = bits & M32
    if (u & 0x7F800000) >= 0x4F000000:
        return 0x80000000 if (u & 0x80000000) else 0x7FFFFFFF
    return math.trunc(v) & M32


def _itof(bits: int, sc: int) -> int:
    """PCSX2 intToFloat<sc>: s32 -> f32 (chop), then scale by 2^-sc."""
    f = F(B(float(sl(bits & M32, 32))))
    if sc:
        return B(f / (1 << sc))
    return B(f)


def _clip_word(fs_bits: list[int], ft_w: int, old_clip: int) -> int:
    """PCSX2 _vuCLIP: integer sign-magnitude comparison of fs.xyz against +-|ft.w|."""
    w = (ft_w & 0x7FFFFFFF) if (ft_w & 0x7F800000) else 0x007FFFFF
    fl = 0
    for i in range(3):
        b = fs_bits[i] & M32
        if sx32(b) > w:
            fl |= 1 << (2 * i)
        if sx32(b ^ 0x80000000) > w:
            fl |= 2 << (2 * i)
    return ((old_clip << 6) | fl) & 0xFFFFFF


class VU0:
    def __init__(self):
        self.vf = [[0, 0, 0, 0] for _ in range(32)]
        self.vf[0] = [0, 0, 0, 0x3F800000]
        self.vi = [0] * 32
        self.vi[20] = 0x3F800000  # R register always has exponent 127 (1.0 .. 2.0)
        self.acc = [0, 0, 0, 0]
        self.q = 0x3F800000
        self.vi[22] = 0x3F800000
        self.micro = bytearray(0x1000)
        self.data = bytearray(0x1000)
        self.cycle = 0
        self.mac = 0
        self.statusflag = 0
        self.clipflag = 0
        self.icount = 0
        # Micro-mode pipeline state (mirrors PCSX2 VURegs fmac/fdiv/VI_BACKUP)
        self._fmac: list[list] = []
        self._fdiv: list | None = None  # [sCycle, latency, q_bits, status_bits]
        self._vi_bk_cycles = 0
        self._vi_bk_reg = 0
        self._vi_bk_val = 0

    def reset_regs(self):
        self.vf = [[0, 0, 0, 0] for _ in range(32)]
        self.vf[0] = [0, 0, 0, 0x3F800000]
        self.vi = [0] * 32
        self.vi[20] = 0x3F800000
        self.vi[22] = 0x3F800000
        self.acc = [0, 0, 0, 0]
        self.q = 0x3F800000
        self.mac = 0
        self.statusflag = 0
        self.clipflag = 0
        self._fmac.clear()
        self._fdiv = None
        self._vi_bk_cycles = 0

    # ---- helpers
    def vset(self, r: int, dest: int, vals: list[int]):
        if r == 0:
            return
        vf_r = self.vf[r]
        for i in range(4):
            if dest & (8 >> i):
                vf_r[i] = vals[i] & M32

    def _update_mac_status(self, bfs: list[tuple[int, bool, bool]], dest: int, clear_unset: bool):
        """Update internal mac & statusflag (bits 0..3) per PCSX2 VU_MAC_UPDATE + VU_STAT_UPDATE."""
        mac = 0 if clear_unset else self.mac
        for i in range(4):
            sh = 3 - i
            if dest & (8 >> i):
                v, ovf, udf = bfs[i]
                mac &= ~(0x1111 << sh)
                if v & 0x80000000:
                    mac |= 0x0010 << sh
                if udf:
                    mac |= 0x0101 << sh
                elif ovf:
                    mac |= 0x1000 << sh
                elif (v & 0x7FFFFFFF) == 0:
                    mac |= 0x0001 << sh
            elif clear_unset:
                pass
        self.mac = mac
        st = 0
        if mac & 0x000F: st |= 1
        if mac & 0x00F0: st |= 2
        if mac & 0x0F00: st |= 4
        if mac & 0xF000: st |= 8
        self.statusflag = st

    def _sync_ms_macro(self):
        st = self.statusflag & 0xF
        self.vi[16] = (self.vi[16] & 0xFC0) | st | (st << 6)
        self.vi[17] = self.mac

    def _backup_vi(self, reg: int):
        if reg == 0 or reg >= 16:
            return
        if self._vi_bk_cycles > 0 and reg == self._vi_bk_reg:
            self._vi_bk_cycles = 2
            return
        self._vi_bk_cycles = 2
        self._vi_bk_reg = reg
        self._vi_bk_val = self.vi[reg] & 0xFFFF

    def _read_branch_vi(self, reg: int) -> int:
        if self._vi_bk_cycles > 0 and reg == self._vi_bk_reg:
            return sl(self._vi_bk_val, 16)
        return sl(self.vi[reg] & 0xFFFF, 16)

    # ---- pipeline helpers (micro mode)
    def _test_fmac_stall(self, reg: int, xyzw: int):
        if not reg or not xyzw:
            return
        cyc = self.cycle
        for e in self._fmac:
            if (cyc - e[0]) < 4:
                if (e[1] == reg and (e[2] & xyzw)) or (e[3] == reg and (e[4] & xyzw)):
                    nxt = e[0] + 4
                    if nxt > self.cycle:
                        self.cycle = nxt

    def _flush_fmac_entry(self, e: list):
        flagreg = e[5]
        if flagreg & _FLAG_CLIP:
            self.vi[18] = e[8]
        if flagreg & _FLAG_STATUS:
            if flagreg & _FLAG_MAC:
                st = e[7]
                self.vi[16] = (self.vi[16] & 0x30) | (st & 0xFC0) | (st & 0xF)
                self.vi[17] = e[6]
            else:
                self.vi[16] = (self.vi[16] & 0x3F) | (e[7] & 0xFC0)
        elif flagreg & _FLAG_MAC:
            st = e[7] & 0xF
            self.vi[16] = (self.vi[16] & 0xFF0) | st | (st << 6)
            self.vi[17] = e[6]

    def _flush_ready_pipes(self):
        while self._fmac and (self.cycle - self._fmac[0][0]) >= 4:
            self._flush_fmac_entry(self._fmac.pop(0))
        if self._fdiv is not None and (self.cycle - self._fdiv[0]) >= self._fdiv[1]:
            _, _, q_bits, fst = self._fdiv
            self._fdiv = None
            self.q = self.vi[22] = q_bits
            self.vi[16] = (self.vi[16] & 0xFCF) | (fst & 0xC30)

    def _flush_all_pipes(self):
        if self._fdiv is not None:
            sc, lat, q_bits, fst = self._fdiv
            self._fdiv = None
            self.q = self.vi[22] = q_bits
            self.vi[16] = (self.vi[16] & 0xFCF) | (fst & 0xC30)
            if (self.cycle - sc) < lat:
                self.cycle = sc + lat
        while self._fmac:
            e = self._fmac.pop(0)
            self._flush_fmac_entry(e)
            if (self.cycle - e[0]) < 4:
                self.cycle = e[0] + 4

    # ---- upper (FMAC) instructions: shared by macro and micro mode.
    def _upper_regs(self, ins: int):
        """Return (pipe, vf_w, vf_wxyzw, vf_r0, vf_r0xyzw, vf_r1, vf_r1xyzw, flagreg) for stall/pipe tracking."""
        fn = ins & 63
        dest, ft, fs, fd = (ins >> 21) & 0xF, (ins >> 16) & 31, (ins >> 11) & 31, (ins >> 6) & 31
        if fn < 0x3C:
            if fn < 0x1C:
                g, bc = fn >> 2, fn & 3
                fl = 0 if g in (4, 5) else _FLAG_MAC
                return _FMAC_PIPE, fd, dest, fs, dest, ft, 8 >> bc, fl
            if fn in (0x1C, 0x1E, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27):
                return _FMAC_PIPE, fd, dest, fs, dest, 0, 0, _FLAG_MAC
            if fn in (0x1D, 0x1F):
                return _FMAC_PIPE, fd, dest, fs, dest, 0, 0, 0
            if fn in (0x28, 0x29, 0x2A, 0x2C, 0x2D):
                return _FMAC_PIPE, fd, dest, fs, dest, ft, dest, _FLAG_MAC
            if fn in (0x2B, 0x2F):
                return _FMAC_PIPE, fd, dest, fs, dest, ft, dest, 0
            if fn == 0x2E:  # opmsub
                return _FMAC_PIPE, fd, 0xE, fs, 0xE, ft, 0xE, _FLAG_MAC
            return 0, 0, 0, 0, 0, 0, 0, 0
        op2 = (fn & 3) | (((ins >> 6) & 0x1F) << 2)
        if op2 == 0x2F:  # nop
            return 0, 0, 0, 0, 0, 0, 0, 0
        if op2 < 0x10 or (0x18 <= op2 <= 0x1B):
            return _FMAC_PIPE, 0, dest, fs, dest, ft, 8 >> (op2 & 3), _FLAG_MAC
        if 0x10 <= op2 <= 0x17 or op2 == 0x1D:  # itof / ftoi / abs
            return _FMAC_PIPE, ft, dest, fs, dest, 0, 0, 0
        if op2 in (0x1C, 0x1E, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27):
            return _FMAC_PIPE, 0, dest, fs, dest, 0, 0, _FLAG_MAC
        if op2 == 0x1F:  # clipw
            return _FMAC_PIPE, 0, 0, fs, 0xE, ft, 0x1, _FLAG_CLIP
        if op2 in (0x28, 0x29, 0x2A, 0x2C, 0x2D):
            return _FMAC_PIPE, 0, dest, fs, dest, ft, dest, _FLAG_MAC
        if op2 == 0x2E:  # opmula
            return _FMAC_PIPE, 0, 0xE, fs, 0xE, ft, 0xE, _FLAG_MAC
        return 0, 0, 0, 0, 0, 0, 0, 0

    def upper(self, ins: int) -> list[tuple]:
        """Decode/execute an upper op; returns pending writes so micro mode can apply them after the lower half."""
        fn = ins & 63
        dest, ft, fs, fd = (ins >> 21) & 0xF, (ins >> 16) & 31, (ins >> 11) & 31, (ins >> 6) & 31
        Sb, Tb = self.vf[fs], self.vf[ft]
        S = [F(x) for x in Sb]
        T = [F(x) for x in Tb]
        A = [F(x) for x in self.acc]
        Ib = self.vi[21] & M32
        I = F(Ib)
        out: list[tuple] = []

        def wr_mac(vals, to_acc=False, d=dest, clear_unset=True):
            bfs = [BF(v) for v in vals]
            out.append(("acc_mac", d, bfs, clear_unset) if to_acc else ("vf_mac", fd, d, bfs, clear_unset))

        if fn < 0x3C:
            bc = fn & 3
            if fn < 0x1C:
                g = fn >> 2
                if g == 4:  # vmax{x,y,z,w} - NO MAC/Status flags!
                    tbc = Tb[bc]
                    out.append(("vf", fd, dest, [fp_max(s, tbc) for s in Sb]))
                    return out
                if g == 5:  # vmini{x,y,z,w} - NO MAC/Status flags!
                    tbc = Tb[bc]
                    out.append(("vf", fd, dest, [fp_min(s, tbc) for s in Sb]))
                    return out
                t = T[bc]
                if g == 0: vals = [_add(s, t) for s in S]
                elif g == 1: vals = [_add(s, -t) for s in S]
                elif g == 2: vals = [_add(a, _ch(s * t)) for a, s in zip(A, S)]
                elif g == 3: vals = [_add(a, -_ch(s * t)) for a, s in zip(A, S)]
                else: vals = [s * t for s in S]  # g == 6: vmul{x,y,z,w}
                wr_mac(vals)
                return out
            if fn == 0x1D:  # vmaxi - NO flags
                out.append(("vf", fd, dest, [fp_max(s, Ib) for s in Sb]))
                return out
            if fn == 0x1F:  # vminii - NO flags
                out.append(("vf", fd, dest, [fp_min(s, Ib) for s in Sb]))
                return out
            if fn == 0x2B:  # vmax - NO flags
                out.append(("vf", fd, dest, [fp_max(s, t) for s, t in zip(Sb, Tb)]))
                return out
            if fn == 0x2F:  # vmini - NO flags
                out.append(("vf", fd, dest, [fp_min(s, t) for s, t in zip(Sb, Tb)]))
                return out
            if fn == 0x2E:  # opmsub: xyz only, does NOT clear w MAC bits
                v = [_add(A[0], -_ch(S[1] * T[2])), _add(A[1], -_ch(S[2] * T[0])), _add(A[2], -_ch(S[0] * T[1])), 0.0]
                wr_mac(v, to_acc=False, d=0xE, clear_unset=False)
                return out
            Q = F(self.q) if fn in (0x1C, 0x20, 0x21, 0x24, 0x25) else 0.0
            if fn == 0x1C: wr_mac([s * Q for s in S])
            elif fn == 0x1E: wr_mac([s * I for s in S])
            elif fn == 0x20: wr_mac([_add(s, Q) for s in S])
            elif fn == 0x21: wr_mac([_add(a, _ch(s * Q)) for a, s in zip(A, S)])
            elif fn == 0x22: wr_mac([_add(s, I) for s in S])
            elif fn == 0x23: wr_mac([_add(a, _ch(s * I)) for a, s in zip(A, S)])
            elif fn == 0x24: wr_mac([_add(s, -Q) for s in S])
            elif fn == 0x25: wr_mac([_add(a, -_ch(s * Q)) for a, s in zip(A, S)])
            elif fn == 0x26: wr_mac([_add(s, -I) for s in S])
            elif fn == 0x27: wr_mac([_add(a, -_ch(s * I)) for a, s in zip(A, S)])
            elif fn == 0x28: wr_mac([_add(s, t) for s, t in zip(S, T)])
            elif fn == 0x29: wr_mac([_add(a, _ch(s * t)) for a, s, t in zip(A, S, T)])
            elif fn == 0x2A: wr_mac([s * t for s, t in zip(S, T)])
            elif fn == 0x2C: wr_mac([_add(s, -t) for s, t in zip(S, T)])
            elif fn == 0x2D: wr_mac([_add(a, -_ch(s * t)) for a, s, t in zip(A, S, T)])
            else:
                raise Unsupported(f"VU upper op {fn:#x}")
            return out

        op2 = (fn & 3) | (((ins >> 6) & 0x1F) << 2)
        if op2 < 0x10:
            g, t = op2 >> 2, T[op2 & 3]
            if g == 0: vals = [_add(s, t) for s in S]
            elif g == 1: vals = [_add(s, -t) for s in S]
            elif g == 2: vals = [_add(a, _ch(s * t)) for a, s in zip(A, S)]
            else: vals = [_add(a, -_ch(s * t)) for a, s in zip(A, S)]
            wr_mac(vals, to_acc=True)
        elif 0x10 <= op2 <= 0x13:  # itofN - NO flags
            sc = (0, 4, 12, 15)[op2 - 0x10]
            out.append(("vf", ft, dest, [_itof(x, sc) for x in Sb]))
        elif 0x14 <= op2 <= 0x17:  # ftoiN - NO flags
            sc = (0, 4, 12, 15)[op2 - 0x14]
            out.append(("vf", ft, dest, [_ftoi(x, sc) for x in Sb]))
        elif 0x18 <= op2 <= 0x1B:
            t = T[op2 & 3]
            wr_mac([s * t for s in S], to_acc=True)
        elif op2 == 0x1C:
            Q = F(self.q)
            wr_mac([s * Q for s in S], to_acc=True)
        elif op2 == 0x1D:  # abs - NO flags
            out.append(("vf", ft, dest, [x & 0x7FFFFFFF for x in Sb]))
        elif op2 == 0x1E:
            wr_mac([s * I for s in S], to_acc=True)
        elif op2 == 0x1F:  # clipw.xyz fs, ft
            out.append(("clip", _clip_word(Sb, Tb[3], self.clipflag)))
        elif op2 in (0x20, 0x22, 0x24, 0x26):
            k = F(self.q) if op2 in (0x20, 0x24) else I
            wr_mac([_add(s, k) if op2 in (0x20, 0x22) else _add(s, -k) for s in S], to_acc=True)
        elif op2 in (0x21, 0x23, 0x25, 0x27):
            k = F(self.q) if op2 in (0x21, 0x25) else I
            wr_mac([_add(a, _ch(s * k)) if op2 in (0x21, 0x23) else _add(a, -_ch(s * k)) for a, s in zip(A, S)],
                   to_acc=True)
        elif op2 == 0x28: wr_mac([_add(s, t) for s, t in zip(S, T)], to_acc=True)
        elif op2 == 0x29: wr_mac([_add(a, _ch(s * t)) for a, s, t in zip(A, S, T)], to_acc=True)
        elif op2 == 0x2A: wr_mac([s * t for s, t in zip(S, T)], to_acc=True)
        elif op2 == 0x2C: wr_mac([_add(s, -t) for s, t in zip(S, T)], to_acc=True)
        elif op2 == 0x2D: wr_mac([_add(a, -_ch(s * t)) for a, s, t in zip(A, S, T)], to_acc=True)
        elif op2 == 0x2E:  # opmula: xyz only, does NOT clear w MAC bits
            v = [S[1] * T[2], S[2] * T[0], S[0] * T[1], 0.0]
            wr_mac(v, to_acc=True, d=0xE, clear_unset=False)
        elif op2 == 0x2F:
            pass  # nop
        else:
            raise Unsupported(f"VU upper special op {op2:#x}")
        return out

    def apply(self, writes: list[tuple], macro: bool = True):
        for w in writes:
            kind = w[0]
            if kind == "vf_mac":
                _, r, dest, bfs, clear_unset = w
                self.vset(r, dest, [b[0] for b in bfs])
                self._update_mac_status(bfs, dest, clear_unset)
                if macro:
                    self._sync_ms_macro()
            elif kind == "acc_mac":
                _, dest, bfs, clear_unset = w
                for i in range(4):
                    if dest & (8 >> i):
                        self.acc[i] = bfs[i][0]
                self._update_mac_status(bfs, dest, clear_unset)
                if macro:
                    self._sync_ms_macro()
            elif kind == "vf":
                _, r, dest, bits = w
                self.vset(r, dest, bits)
            elif kind == "clip":
                self.clipflag = w[1]
                if macro:
                    self.vi[18] = w[1]

    # ---- ops that exist in macro mode as COP2 special2 and in micro mode as lower ops
    def _dmem(self, addr_qw: int) -> int:
        return (addr_qw & 0xFF) * 16  # 4 KB data memory, wraps

    def _fdiv_op(self, op2: int, fs_bits: int, ft_bits: int, macro: bool):
        fst = 0
        if op2 == 0x38:  # vdiv
            if (ft_bits & 0x7F800000) == 0:
                fst = 0x10 if (fs_bits & 0x7F800000) == 0 else 0x20
                q_bits = ((fs_bits ^ ft_bits) & 0x80000000) | FMAX_BITS
            else:
                q_bits = B(F(fs_bits) / F(ft_bits))
            lat = 7
        elif op2 == 0x39:  # vsqrt
            if ft_bits & 0x80000000:
                fst = 0x10
            if (ft_bits & 0x7F800000) == 0:
                q_bits = 0  # sqrt(+-0) = +0
            else:
                q_bits = B(math.sqrt(abs(F(ft_bits))))
            lat = 7
        else:  # 0x3A: vrsqrt (chopped single-precision sqrt, then chopped single-precision div)
            if ft_bits & 0x80000000:
                fst = 0x10
            if (ft_bits & 0x7F800000) == 0:
                fst |= 0x10 if (fs_bits & 0x7F800000) == 0 else 0x20
                q_bits = (fs_bits & 0x80000000) | FMAX_BITS
            else:
                d = F(B(math.sqrt(abs(F(ft_bits)))))
                q_bits = B(F(fs_bits) / d)
            lat = 13

        if macro:
            self.q = self.vi[22] = q_bits
            self.vi[16] = (self.vi[16] & 0x3CF) | fst | (fst << 6)
        else:
            self._fdiv = [self.cycle, lat, q_bits, fst | (fst << 6)]

    def common_lower(self, op2: int, ins: int, macro: bool = False) -> bool:
        dest, ft, fs = (ins >> 21) & 0xF, (ins >> 16) & 31, (ins >> 11) & 31
        it, is_ = ft & 0xF, fs & 0xF
        vi = self.vi
        if op2 == 0x30:  # move
            self.vset(ft, dest, list(self.vf[fs]))
        elif op2 == 0x31:  # mr32
            x = self.vf[fs]
            self.vset(ft, dest, [x[1], x[2], x[3], x[0]])
        elif op2 in (0x34, 0x35, 0x36, 0x37):  # lqi sqi lqd sqd
            reg = is_ if op2 in (0x34, 0x36) else it
            if not macro:
                self._backup_vi(reg)
            if op2 in (0x36, 0x37) and reg:
                vi[reg] = (vi[reg] - 1) & 0xFFFF
            a = self._dmem(vi[reg])
            if op2 in (0x34, 0x36):
                self.vset(ft, dest, lanes(int.from_bytes(self.data[a:a + 16], "little"), 32))
            else:
                cur = lanes(int.from_bytes(self.data[a:a + 16], "little"), 32)
                for i in range(4):
                    if dest & (8 >> i):
                        cur[i] = self.vf[fs][i]
                self.data[a:a + 16] = join(cur, 32).to_bytes(16, "little")
            if op2 in (0x34, 0x35) and reg:
                vi[reg] = (vi[reg] + 1) & 0xFFFF
        elif op2 in (0x38, 0x39, 0x3A):  # div / sqrt / rsqrt
            fsf, ftf = (ins >> 21) & 3, (ins >> 23) & 3
            self._fdiv_op(op2, self.vf[fs][fsf], self.vf[ft][ftf], macro)
        elif op2 == 0x3B:  # waitq
            if self._fdiv is not None:
                _, _, q_bits, fst = self._fdiv
                self._fdiv = None
                self.q = self.vi[22] = q_bits
                self.vi[16] = (self.vi[16] & 0xFCF) | (fst & 0xC30)
        elif op2 == 0x3C:  # mtir it, fs.fsf
            if it:
                if not macro:
                    self._backup_vi(it)
                vi[it] = self.vf[fs][(ins >> 21) & 3] & 0xFFFF
        elif op2 == 0x3D:  # mfir ft, is
            self.vset(ft, dest, [sx16(vi[is_] & 0xFFFF) & M32] * 4)
        elif op2 in (0x3E, 0x3F):  # ilwr / iswr
            a = self._dmem(vi[is_])
            if op2 == 0x3E:
                if it:
                    val = vi[it]
                    for i in range(4):
                        if dest & (8 >> i):
                            val = int.from_bytes(self.data[a + 4 * i:a + 4 * i + 2], "little")
                    vi[it] = val
            else:
                for i in range(4):
                    if dest & (8 >> i):
                        self.data[a + 4 * i:a + 4 * i + 4] = (vi[it] & 0xFFFF).to_bytes(4, "little")
        elif op2 == 0x40:  # rnext (PCSX2 VUops.cpp:1285-1321)
            if ft:
                r = vi[20] & M32
                x = (r >> 4) & 1
                y = (r >> 22) & 1
                r = (((r << 1) ^ (x ^ y)) & 0x7FFFFF) | 0x3F800000
                vi[20] = r
                self.vset(ft, dest, [r] * 4)
        elif op2 == 0x41:  # rget
            self.vset(ft, dest, [(vi[20] & 0x7FFFFF) | 0x3F800000] * 4)
        elif op2 == 0x42:  # rinit
            vi[20] = (self.vf[fs][(ins >> 21) & 3] & 0x7FFFFF) | 0x3F800000
        elif op2 == 0x43:  # rxor
            vi[20] = ((vi[20] ^ self.vf[fs][(ins >> 21) & 3]) & 0x7FFFFF) | 0x3F800000
        else:
            return False
        return True

    def macro_integer(self, fn: int, ins: int) -> bool:
        """viadd/visub/viaddi/viand/vior issued as COP2 (fn 0x30..0x35)."""
        it, is_, id_ = (ins >> 16) & 0xF, (ins >> 11) & 0xF, (ins >> 6) & 0xF
        a, b = self.vi[is_] & 0xFFFF, self.vi[it] & 0xFFFF
        if fn == 0x32:
            imm5 = (ins >> 6) & 31
            v, tgt = a + (imm5 - 32 if imm5 & 16 else imm5), it
        elif fn in (0x30, 0x31, 0x34, 0x35):
            v, tgt = {0x30: a + b, 0x31: a - b, 0x34: a & b, 0x35: a | b}[fn], id_
        else:
            return False
        if tgt:
            self.vi[tgt] = v & 0xFFFF
        return True

    # ---- micro mode lower decode / hazard info
    def _lower_regs(self, ins: int):
        """Return (pipe, vf_w, vf_wxyzw, vf_r0, vf_r0xyzw, vf_r1, vf_r1xyzw, flagreg)."""
        op = ins >> 25
        dest, ft, fs = (ins >> 21) & 0xF, (ins >> 16) & 31, (ins >> 11) & 31
        if op == 0x40:
            fn = ins & 63
            if fn < 0x3C:
                return 0, 0, 0, 0, 0, 0, 0, 0
            op2 = (fn & 3) | (((ins >> 6) & 0x1F) << 2)
            if op2 == 0x30: return _FMAC_PIPE, ft, dest, fs, dest, 0, 0, 0
            if op2 == 0x31:
                rxy = ((dest & 8) >> 1) | ((dest & 4) >> 1) | ((dest & 2) >> 1) | ((dest & 1) << 3)
                return _FMAC_PIPE, ft, dest, fs, rxy, 0, 0, 0
            if op2 in (0x34, 0x36): return _FMAC_PIPE, ft, dest, 0, 0, 0, 0, 0
            if op2 in (0x35, 0x37): return _FMAC_PIPE, 0, 0, fs, dest, 0, 0, 0
            if op2 == 0x38 or op2 == 0x3A:
                return _FDIV_PIPE, 0, 0, fs, 8 >> ((ins >> 21) & 3), ft, 8 >> ((ins >> 23) & 3), 0
            if op2 == 0x39:
                return _FDIV_PIPE, 0, 0, 0, 0, ft, 8 >> ((ins >> 23) & 3), 0
            if op2 == 0x3B:
                return _FDIV_PIPE, 0, 0, 0, 0, 0, 0, 0
            if op2 == 0x3C: return _FMAC_PIPE, 0, 0, fs, 8 >> ((ins >> 21) & 3), 0, 0, 0
            if op2 == 0x3D: return _FMAC_PIPE, ft, dest, 0, 0, 0, 0, 0
            if op2 in (0x40, 0x41): return _FMAC_PIPE, ft, dest, 0, 0, 0, 0, 0
            if op2 in (0x42, 0x43): return _FMAC_PIPE, 0, 0, fs, 8 >> ((ins >> 21) & 3), 0, 0, 0
            return 0, 0, 0, 0, 0, 0, 0, 0
        if op == 0x00: return _FMAC_PIPE, ft, dest, 0, 0, 0, 0, 0
        if op == 0x01: return _FMAC_PIPE, 0, 0, fs, dest, 0, 0, 0
        if op == 0x11: return _FMAC_PIPE, 0, 0, 0, 0, 0, 0, _FLAG_CLIP    # fcset
        if op == 0x15: return _FMAC_PIPE, 0, 0, 0, 0, 0, 0, _FLAG_STATUS  # fsset
        if 0x28 <= op <= 0x2F: return _BRANCH_PIPE, 0, 0, 0, 0, 0, 0, 0
        return 0, 0, 0, 0, 0, 0, 0, 0

    def lower(self, ins: int, pc: int) -> int | None:
        """Execute a lower op in micro mode. Returns a branch target (instruction index) or None."""
        op = ins >> 25
        dest, ft, fs = (ins >> 21) & 0xF, (ins >> 16) & 31, (ins >> 11) & 31
        it, is_ = ft & 0xF, fs & 0xF
        imm11 = ins & 0x7FF
        simm11 = imm11 - 0x800 if imm11 & 0x400 else imm11
        vi = self.vi
        if op == 0x40:
            fn = ins & 63
            if fn < 0x3C:
                id_ = (ins >> 6) & 0xF
                a, b = vi[is_] & 0xFFFF, vi[it] & 0xFFFF
                if fn == 0x30: v, t = a + b, id_
                elif fn == 0x31: v, t = a - b, id_
                elif fn == 0x32:
                    imm5 = (ins >> 6) & 31; v, t = a + (imm5 - 32 if imm5 & 16 else imm5), it
                elif fn == 0x34: v, t = a & b, id_
                elif fn == 0x35: v, t = a | b, id_
                else:
                    raise Unsupported(f"VU lower fn {fn:#x}")
                if t:
                    self._backup_vi(t)
                    vi[t] = v & 0xFFFF
                return None
            op2 = (fn & 3) | (((ins >> 6) & 0x1F) << 2)
            if self.common_lower(op2, ins, macro=False):
                return None
            if op2 in (0x64, 0x68, 0x69, 0x6C) or op2 >= 0x70:
                if op2 == 0x69 and it:   # xitop: VU0 ITOP register -> 0
                    vi[it] = 0
                return None
            raise Unsupported(f"VU lower special {op2:#x}")
        if op in (0x00, 0x01, 0x04, 0x05):
            base = vi[it] if op == 0x01 else vi[is_]
            a = self._dmem((base + simm11) & 0xFFFF)
            if op == 0x00:    # lq.dest ft, imm(is)
                self.vset(ft, dest, lanes(int.from_bytes(self.data[a:a + 16], "little"), 32))
            elif op == 0x01:  # sq.dest fs, imm(it)
                cur = lanes(int.from_bytes(self.data[a:a + 16], "little"), 32)
                for i in range(4):
                    if dest & (8 >> i):
                        cur[i] = self.vf[fs][i]
                self.data[a:a + 16] = join(cur, 32).to_bytes(16, "little")
            elif op == 0x04:  # ilw.dest it, imm(is)
                if it:
                    val = vi[it]
                    for i in range(4):
                        if dest & (8 >> i):
                            val = int.from_bytes(self.data[a + 4 * i:a + 4 * i + 2], "little")
                    vi[it] = val
            else:             # isw.dest it, imm(is)
                for i in range(4):
                    if dest & (8 >> i):
                        self.data[a + 4 * i:a + 4 * i + 4] = (vi[it] & 0xFFFF).to_bytes(4, "little")
            return None
        if op in (0x08, 0x09):  # iaddiu / isubiu (imm15)
            imm15 = ((ins >> 10) & 0x7800) | (ins & 0x7FF)
            if it:
                self._backup_vi(it)
                vi[it] = (vi[is_] + (imm15 if op == 8 else -imm15)) & 0xFFFF
            return None
        if 0x10 <= op <= 0x1C:
            imm24 = ins & 0xFFFFFF
            clip = vi[18] & 0xFFFFFF
            mac, st = vi[17] & 0xFFFF, vi[16] & 0xFFF
            imm12 = ((ins >> 10) & 0x800) | (ins & 0x7FF)
            if op == 0x10: vi[1] = int(clip == imm24)
            elif op == 0x11: self.clipflag = imm24
            elif op == 0x12: vi[1] = int((clip & imm24) != 0)
            elif op == 0x13: vi[1] = int((clip | imm24) == 0xFFFFFF)
            elif op == 0x14: it and vi.__setitem__(it, int(st == imm12))
            elif op == 0x15: self.statusflag = (imm12 & 0xFC0) | (self.statusflag & 0x3F)
            elif op == 0x16: it and vi.__setitem__(it, st & imm12)
            elif op == 0x17: it and vi.__setitem__(it, st | imm12)
            elif op == 0x18: it and vi.__setitem__(it, int(mac == (vi[is_] & 0xFFFF)))
            elif op == 0x1A: it and vi.__setitem__(it, mac & (vi[is_] & 0xFFFF))
            elif op == 0x1B: it and vi.__setitem__(it, mac | (vi[is_] & 0xFFFF))
            elif op == 0x1C: it and vi.__setitem__(it, clip & 0xFFF)
            return None
        if op in (0x20, 0x21):  # b / bal
            if op == 0x21 and it:
                vi[it] = (pc + 2) & 0xFFFF
            return pc + 1 + simm11
        if op in (0x24, 0x25):  # jr / jalr
            tgt = vi[is_] & 0x1FF
            if op == 0x25 and it:
                vi[it] = (pc + 2) & 0xFFFF
            return tgt
        if 0x28 <= op <= 0x2F:
            a, b = self._read_branch_vi(is_), self._read_branch_vi(it)
            cond = {0x28: a == b, 0x29: a != b, 0x2C: a < 0, 0x2D: a > 0, 0x2E: a <= 0, 0x2F: a >= 0}.get(op)
            if cond is None:
                raise Unsupported(f"VU branch op {op:#x}")
            return pc + 1 + simm11 if cond else None
        raise Unsupported(f"VU lower op {op:#x}")

    def run_micro(self, start: int, max_insns: int = 200_000):
        """Run the microprogram at instruction index `start` until an E-bit instruction (+ its delay slot)."""
        pc, branch_to, end_after = start & 0x1FF, None, False
        self.mac = self.vi[17] & 0xFFFF
        self.statusflag = self.vi[16] & 0xFFF
        self.clipflag = self.vi[18] & 0xFFFFFF
        self.vi[22] = self.q
        self._fmac.clear()
        self._fdiv = None
        self._vi_bk_cycles = 0
        n = 0
        while True:
            n += 1
            if n > max_insns:
                raise Unsupported("VU0 microprogram did not end")
            lo = int.from_bytes(self.micro[pc * 8:pc * 8 + 4], "little")
            up = int.from_bytes(self.micro[pc * 8 + 4:pc * 8 + 8], "little")
            self.cycle += 1
            cycles_before = self.cycle - 1

            up_code = up & 0x07FFFFFF
            u_pipe, u_vw, u_vwm, u_vr0, u_vr0m, u_vr1, u_vr1m, u_fl = self._upper_regs(up_code)
            if u_pipe == _FMAC_PIPE:
                self._test_fmac_stall(u_vr0, u_vr0m)
                self._test_fmac_stall(u_vr1, u_vr1m)

            is_i_bit = bool(up & 0x80000000)
            if is_i_bit:
                l_pipe = l_vw = l_vwm = l_fl = 0
            else:
                l_pipe, l_vw, l_vwm, l_vr0, l_vr0m, l_vr1, l_vr1m, l_fl = self._lower_regs(lo)
                if l_pipe == _FMAC_PIPE:
                    self._test_fmac_stall(l_vr0, l_vr0m)
                    self._test_fmac_stall(l_vr1, l_vr1m)
                elif l_pipe == _FDIV_PIPE:
                    self._test_fmac_stall(l_vr0, l_vr0m)
                    self._test_fmac_stall(l_vr1, l_vr1m)
                    if self._fdiv is not None:
                        nxt = self._fdiv[0] + self._fdiv[1]
                        if nxt > self.cycle:
                            self.cycle = nxt

            # Flush FMAC / FDIV pipes that reached maturity (including after any RAW/FDIV stalls!)
            self._flush_ready_pipes()

            # Decrement VI_BACKUP hazard counter by elapsed cycles (PCSX2 VU0microInterp.cpp:76,100)
            if self._vi_bk_cycles > 0:
                elapsed = self.cycle - cycles_before
                self._vi_bk_cycles = max(0, self._vi_bk_cycles - elapsed)

            # Execute upper (deferred VF/ACC/CLIP writes so lower sees pre-pair registers)
            writes = self.upper(up_code)
            tgt = None
            if is_i_bit:
                self.vi[21] = lo
            else:
                # PCSX2 VU0microInterp.cpp:106,121: discard lower if conflicting VF or CLIP write with upper
                discard = (u_vw and l_vw == u_vw) or ((u_fl & _FLAG_CLIP) and (l_fl & _FLAG_CLIP))
                if not discard:
                    tgt = self.lower(lo, pc)
            self.apply(writes, macro=False)

            if u_pipe == _FMAC_PIPE or l_pipe == _FMAC_PIPE:
                flagreg = u_fl | l_fl
                self._fmac.append([
                    self.cycle,
                    u_vw if u_pipe == _FMAC_PIPE else 0, u_vwm if u_pipe == _FMAC_PIPE else 0,
                    l_vw if l_pipe == _FMAC_PIPE else 0, l_vwm if l_pipe == _FMAC_PIPE else 0,
                    flagreg, self.mac, self.statusflag, self.clipflag,
                ])

            if end_after:
                self._vi_bk_cycles = 0
                self._flush_all_pipes()
                self.icount += n
                return
            if up & 0x40000000:  # E bit: one more instruction (delay slot) then stop
                end_after = True
            if branch_to is not None:
                pc, branch_to = branch_to & 0x1FF, None
            else:
                pc = (pc + 1) & 0x1FF
            if tgt is not None:
                branch_to = tgt
