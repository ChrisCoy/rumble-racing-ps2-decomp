"""IPU (the EE's MPEG-2 decoder chip), its DMA channels 3 (fromIPU) / 4 (toIPU) and the scratchpad DMA channels 8/9
(fromSPR / toSPR, used by libmpeg's software motion compensation) for the R5900 interpreter.

Sony's libmpeg (SDK 2.1, linked into the game) drives the IPU by polling registers; without a model the interpreter
answered every IPU read with the last value written, so the decoder's wait / start-code loops never ended and
difftest captures of the whole B bucket blew the instruction budget. This model is deterministic, so the original and
the translated function see the same IPU when they issue the same commands; it follows the hardware closely enough
that libmpeg takes its real paths (bitstream parsing on the actual movie data).

Registers (EE User's Manual, IPU chapter):
  IPU_CMD  0x10002000  w: command   r: DATA (bits 0-31) | BUSY (bit 63)
  IPU_CTRL 0x10002010  IFC 0-3, OFC 4-7, CBP 8-13, ECD 14, SCD 15, IDP 16-17, AS 20, IVF 21, QST 22, MP1 23, PCT 24-26,
                       RST 30 (w), BUSY 31
  IPU_BP   0x10002020  BP 0-6, IFC 8-11, FP 16-17
  IPU_TOP  0x10002030  next 32 bitstream bits | BUSY (bit 63: fewer than 32 bits buffered)
  FIFO     0x10007000 out (r), 0x10007010 in (w)
Commands: 0 BCLR, 2 BDEC, 3 VDEC, 4 FDEC, 5 SETIQ, 6 SETVQ, 7 CSC, 9 SETTH (IDEC / PACK unsupported: libmpeg does not
use them). VDEC DATA = value (low 16 bits, signed) | code length << 16, 0 = invalid code (libmpeg's wrapper at 0x1050A0
treats DATA == 0 as the error flag); escape 0x23, MPEG-1 stuffing 0x22.

State at capture time is rebuilt from the register values (see difftest.HW_REGS): the bits still buffered in the
IPU (FP + IFC qwords) are the qwords just before D4_MADR; IPU_TOP is used to check that guess (self.sync).
Unknown at capture: IQ/VQ tables (defaults), DC predictors (reset values), output FIFO contents (zeros).
"""
from __future__ import annotations

import math
import zlib

from . import mpeg_tables as T

M32, M64 = 0xFFFFFFFF, (1 << 64) - 1
IPU_CMD, IPU_CTRL, IPU_BP, IPU_TOP = 0x10002000, 0x10002010, 0x10002020, 0x10002030
IPU_OUT, IPU_IN = 0x10007000, 0x10007010
D3, D4 = 0x1000B000, 0x1000B400        # CHCR, +0x10 MADR, +0x20 QWC, +0x30 TADR
D_STAT = 0x1000E010
D8, D9 = 0x1000D000, 0x1000D400        # fromSPR / toSPR: CHCR, MADR, QWC, TADR, SADR (+0x80)
STR = 0x100
CTRL_RW = 0x07F30000                    # IDP, AS, IVF, QST, MP1, PCT
ECD, SCD = 1 << 14, 1 << 15
I_TYPE, P_TYPE, B_TYPE, D_TYPE = 1, 2, 3, 4

ZIGZAG = [0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14,
          21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53,
          60, 61, 54, 47, 55, 62, 63]
ALTERNATE = [0, 8, 16, 24, 1, 9, 2, 10, 17, 25, 32, 40, 48, 56, 57, 49, 41, 33, 26, 18, 3, 11, 4, 12, 19, 27, 34, 42,
             50, 58, 35, 43, 51, 59, 20, 28, 5, 13, 6, 14, 21, 29, 36, 44, 52, 60, 37, 45, 53, 61, 22, 30, 7, 15, 23,
             31, 38, 46, 54, 62, 39, 47, 55, 63]
DEFAULT_INTRA = [8, 16, 19, 22, 26, 27, 29, 34, 16, 16, 22, 24, 27, 29, 34, 37, 19, 22, 26, 27, 29, 34, 34, 38,
                 22, 22, 26, 27, 29, 34, 37, 40, 22, 26, 27, 29, 32, 35, 40, 48, 26, 27, 29, 32, 35, 40, 48, 58,
                 26, 27, 29, 34, 38, 46, 56, 69, 27, 29, 35, 38, 46, 56, 69, 83]
NONLINEAR_Q = [0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 14, 16, 18, 20, 22, 24, 28, 32, 36, 40, 44, 48, 52, 56, 64, 72, 80,
               88, 96, 104, 112]
_C = [[(math.sqrt(0.125) if u == 0 else 0.5) * math.cos((2 * x + 1) * u * math.pi / 16) for u in range(8)]
      for x in range(8)]


class Starved(Exception):
    """The command needs more input than DMA channel 4 can deliver right now (the real IPU would stay busy)."""


class VLCError(Exception):
    pass


def idct(blk: list[int]) -> list[int]:
    """Separable float 8x8 IDCT (deterministic; not bit-exact to the chip, which does not matter for difftest)."""
    tmp = [0.0] * 64
    for v in range(8):
        row = blk[v * 8:v * 8 + 8]
        if any(row):
            for x in range(8):
                c = _C[x]
                tmp[v * 8 + x] = sum(c[u] * row[u] for u in range(8) if row[u])
    out = [0] * 64
    for x in range(8):
        col = [tmp[v * 8 + x] for v in range(8)]
        for y in range(8):
            c = _C[y]
            out[y * 8 + x] = int(math.floor(sum(c[v] * col[v] for v in range(8)) + 0.5))
    return out


class IPU:
    def __init__(self, mem, hw: dict[int, int]):
        self.mem = mem
        g = lambda a: int(hw.get(a, 0))  # noqa: E731
        self.data = g(IPU_CMD) & M32
        self.ctrl = g(IPU_CTRL) & (CTRL_RW | 0x3F00 | ECD | SCD)
        bp = g(IPU_BP)
        self.d3 = [g(D3), g(D3 + 0x10), g(D3 + 0x20) & 0xFFFF]
        self.d4 = [g(D4), g(D4 + 0x10), g(D4 + 0x20) & 0xFFFF, g(D4 + 0x30)]
        self.dstat = g(D_STAT)
        # scratchpad DMA (libmpeg's motion compensation pulls reference macroblocks into SPR with toSPR chains)
        self.spr_ch = {D8: [g(D8), g(D8 + 0x10), g(D8 + 0x20) & 0xFFFF, g(D8 + 0x30), g(D8 + 0x80)],
                       D9: [g(D9), g(D9 + 0x10), g(D9 + 0x20) & 0xFFFF, g(D9 + 0x30), g(D9 + 0x80)]}
        tag_id, tag_irq = (self.d4[0] >> 28) & 7, self.d4[0] >> 31
        self.d4_end = ((self.d4[0] >> 2) & 3) == 0 or tag_id in (0, 7) or bool(tag_irq and self.d4[0] & 0x80)
        self.iq = [list(DEFAULT_INTRA), [16] * 64]   # raster order
        self.vq = [0] * 16
        self.th = (0, 0)
        self.dc_pred = [1 << (7 + self._idp())] * 3
        self.pending: int | None = None
        self.cmd_word = 0
        self.out = bytearray([0] * (16 * ((g(IPU_CTRL) >> 4) & 0xF)))
        self.log: list[tuple] = []        # (command word, result) per finished command, for debugging
        # input bits still inside the IPU at capture time = the FP + IFC qwords DMA'd just before D4_MADR
        n = ((bp >> 16) & 3) + ((bp >> 8) & 0xF)
        self.buf = bytearray()
        start = (self.d4[1] - 16 * n)
        for k in range(n):
            self.buf += self._dma_read(start + 16 * k)
        self.bit = bp & 0x7F if n else 0
        top = g(IPU_TOP)
        self.sync = "empty" if not n else "unchecked"
        if n and not top >> 63 and len(self.buf) * 8 - self.bit >= 32:
            self.sync = "ok" if self._peek_raw(32) == top & M32 else "mismatch"

    # ------------------------------------------------------------------ DMA
    def _phys(self, a: int) -> int:
        return 0x70000000 | (a & 0x3FF0) if a & 0x80000000 else a & 0x0FFFFFF0

    def _dma_read(self, a: int) -> bytes:
        return self.mem.read(self._phys(a), 16).to_bytes(16, "little")

    def _ch4_next(self) -> bytes | None:
        d = self.d4
        while d[0] & STR:
            if d[2] > 0:
                q = self._dma_read(d[1])
                d[1] = (d[1] + 16) & M32
                d[2] -= 1
                return q
            if ((d[0] >> 2) & 3) == 0 or self.d4_end:        # normal mode / last chain block done
                d[0] &= ~STR
                self.dstat |= 1 << 4
                return None
            tag = int.from_bytes(self._dma_read(d[3]), "little")
            qwc, tid, irq, addr = tag & 0xFFFF, (tag >> 28) & 7, (tag >> 31) & 1, (tag >> 32) & M32
            d[0] = (d[0] & 0xFFFF) | (((tag >> 16) & 0xFFFF) << 16)
            if tid == 0:                                         # refe
                d[1], d[3], self.d4_end = addr, d[3] + 16, True
            elif tid == 1:                                       # cnt
                d[1] = d[3] + 16; d[3] = d[1] + 16 * qwc
            elif tid == 2:                                       # next
                d[1], d[3] = d[3] + 16, addr
            elif tid in (3, 4):                                  # ref / refs
                d[1], d[3] = addr, d[3] + 16
            elif tid == 7:                                       # end
                d[1], self.d4_end = d[3] + 16, True
            else:
                raise VLCError(f"toIPU DMA tag id {tid} (call/ret) not modelled")
            if irq and d[0] & 0x80:
                self.d4_end = True
            d[2] = qwc
        return None

    def _pump_out(self):
        d = self.d3
        while d[0] & STR and d[2] > 0 and len(self.out) >= 16:
            q = int.from_bytes(self.out[:16], "little")
            del self.out[:16]
            self.mem.write(self._phys(d[1]), 16, q)
            d[1] = (d[1] + 16) & M32
            d[2] -= 1
        if d[0] & STR and d[2] == 0:
            d[0] &= ~STR
            self.dstat |= 1 << 3

    def _topup(self):
        while len(self.buf) // 16 < 10:
            q = self._ch4_next()
            if q is None:
                break
            self.buf += q

    # ------------------------------------------------------------------ bit reader
    def _avail(self) -> int:
        return len(self.buf) * 8 - self.bit

    def _need(self, n: int):
        while self._avail() < n:
            q = self._ch4_next()
            if q is None:
                raise Starved()
            self.buf += q

    def _peek_raw(self, n: int) -> int:
        b0 = self.bit >> 3
        b1 = (self.bit + n + 7) >> 3
        v = int.from_bytes(self.buf[b0:b1], "big")
        return (v >> ((b1 << 3) - self.bit - n)) & ((1 << n) - 1)

    def peek(self, n: int) -> int:
        self._need(n)
        return self._peek_raw(n)

    def skip(self, n: int):
        self._need(n)
        self.bit += n

    def get(self, n: int) -> int:
        v = self.peek(n)
        self.bit += n
        return v

    # ------------------------------------------------------------------ registers
    def _idp(self):
        return (self.ctrl >> 16) & 3

    def busy(self) -> bool:
        self._retry()
        return self.pending is not None or len(self.out) > 128

    def _bp_reg(self) -> int:
        q = len(self.buf) // 16
        fp = min(2, q)
        return (self.bit & 0x7F) | (min(8, q - fp) << 8) | (fp << 16)

    def reg(self, base: int) -> int:
        if base == IPU_CMD:
            return self.data | (int(self.busy()) << 63)
        if base == IPU_CTRL:
            b = self.busy()
            ifc = (self._bp_reg() >> 8) & 0xF
            return self.ctrl | ifc | (min(8, len(self.out) // 16) << 4) | (int(b) << 31)
        if base == IPU_BP:
            self._retry()
            return self._bp_reg()
        if base == IPU_TOP:
            if self.busy():
                return 1 << 63
            self._topup()
            if self._avail() >= 32:
                return self._peek_raw(32)
            n = self._avail()
            return ((self._peek_raw(n) << (32 - n)) if n > 0 else 0) | (1 << 63)
        if base == IPU_OUT:
            q = int.from_bytes(self.out[:16].ljust(16, b"\0"), "little")
            del self.out[:16]
            self._retry()
            return q
        if base in (D3, D3 + 0x10, D3 + 0x20):
            return self.d3[(base - D3) >> 4]
        if base in (D4, D4 + 0x10, D4 + 0x20, D4 + 0x30):
            return self.d4[(base - D4) >> 4]
        if base == D_STAT:
            return self.dstat
        if D8 <= base < D8 + 0x90 or D9 <= base < D9 + 0x90:
            ch = self.spr_ch[base & ~0xFFF | (base & 0x400)]
            i = {0: 0, 0x10: 1, 0x20: 2, 0x30: 3, 0x80: 4}.get(base & 0xF0)
            return ch[i] if i is not None else 0
        return 0

    def read(self, key: int, n: int) -> int:
        base = key & ~0xF
        return (self.reg(base) >> (8 * (key - base))) & ((1 << (8 * n)) - 1)

    def write(self, key: int, n: int, v: int):
        base, off = key & ~0xF, key & 0xF
        if off:
            return                                  # upper halves of the 64-bit registers: read-only / unused
        v &= M64 if n >= 8 else M32
        if base == IPU_CMD:
            self.cmd_word = v & M32
            self.ctrl &= ~(ECD | SCD)
            self.pending = v & M32
            self._retry()
        elif base == IPU_CTRL:
            if v & (1 << 30):                       # RST
                self.buf.clear(); self.bit = 0; self.pending = None; self.out.clear()
                self.ctrl = 0
            self.ctrl = (self.ctrl & ~CTRL_RW) | (v & CTRL_RW)
        elif base == IPU_IN:
            self.buf += (v & ((1 << 128) - 1)).to_bytes(16, "little")
            self._retry()
        elif D3 <= base < D3 + 0x30:
            i = (base - D3) >> 4
            self.d3[i] = v & (0xFFFF if i == 2 else M32)
            self._pump_out()
        elif D4 <= base < D4 + 0x40:
            i = (base - D4) >> 4
            self.d4[i] = v & (0xFFFF if i == 2 else M32)
            if i == 0 and v & STR:
                self.d4_end = ((v >> 2) & 3) == 0    # normal mode: one block; chain mode: until an end tag
            self._topup()
            self._retry()
        elif base == D_STAT:
            self.dstat &= ~(v & 0x3FF)
            self.dstat ^= v & 0x63FF0000
        elif D8 <= base < D8 + 0x90 or D9 <= base < D9 + 0x90:
            cb = base & ~0xFFF | (base & 0x400)
            ch = self.spr_ch[cb]
            i = {0: 0, 0x10: 1, 0x20: 2, 0x30: 3, 0x80: 4}.get(base & 0xF0)
            if i is not None:
                ch[i] = v & (0xFFFF if i == 2 else 0x3FF0 if i == 4 else M32)
                if i == 0 and v & STR:
                    self._spr_dma(cb, ch)

    def _spr_dma(self, cb: int, ch: list[int]):
        """Run a scratchpad DMA to completion (normal mode, toSPR source chain, fromSPR destination chain)."""
        to_spr = cb == D9
        chain = (ch[0] >> 2) & 3 == 1
        end = not chain

        def move():
            for _ in range(ch[2]):
                sa = 0x70000000 | (ch[4] & 0x3FF0)
                if to_spr:
                    self.mem.write(sa, 16, int.from_bytes(self._dma_read(ch[1]), "little"))
                else:
                    self.mem.write(self._phys(ch[1]), 16, self.mem.read(sa, 16))
                ch[1] = (ch[1] + 16) & M32
                ch[4] = (ch[4] + 16) & 0x3FF0
            ch[2] = 0

        for _ in range(100000):
            move()
            if end:
                break
            if to_spr:
                tag = int.from_bytes(self._dma_read(ch[3]), "little")
                if ch[0] & 0x40:                    # TTE: the tag qword goes to SPR too
                    self.mem.write(0x70000000 | (ch[4] & 0x3FF0), 16, tag)
                    ch[4] = (ch[4] + 16) & 0x3FF0
                qwc, tid, irq, addr = tag & 0xFFFF, (tag >> 28) & 7, (tag >> 31) & 1, (tag >> 32) & M32
                if tid == 0:
                    ch[1], ch[3], end = addr, ch[3] + 16, True
                elif tid == 1:
                    ch[1] = ch[3] + 16; ch[3] = ch[1] + 16 * qwc
                elif tid == 2:
                    ch[1], ch[3] = ch[3] + 16, addr
                elif tid in (3, 4):
                    ch[1], ch[3] = addr, ch[3] + 16
                elif tid == 7:
                    ch[1], end = ch[3] + 16, True
                else:
                    raise VLCError(f"toSPR DMA tag id {tid} not modelled")
            else:                                   # fromSPR destination chain: tag sits in SPR
                tag = self.mem.read(0x70000000 | (ch[4] & 0x3FF0), 16)
                ch[4] = (ch[4] + 16) & 0x3FF0
                qwc, tid, irq, addr = tag & 0xFFFF, (tag >> 28) & 7, (tag >> 31) & 1, (tag >> 32) & M32
                ch[1] = addr
                end = tid == 7
            if irq and ch[0] & 0x80:
                end = True
            ch[0] = (ch[0] & 0xFFFF) | (((tag >> 16) & 0xFFFF) << 16)
            ch[2] = qwc
        ch[0] &= ~STR
        self.dstat |= 1 << (9 if to_spr else 8)

    # ------------------------------------------------------------------ commands
    def _retry(self):
        if self.pending is None:
            self._pump_out()
            return
        bit0, pred0 = self.bit, list(self.dc_pred)
        try:
            data, out, ctrl_set = self._exec(self.pending)
        except Starved:
            self.bit, self.dc_pred = bit0, pred0
            return
        except VLCError:
            self.dc_pred = pred0
            data, out, ctrl_set = 0, b"", ECD
        self.log.append((self.pending, data))
        if self.pending >> 28 == 2:
            self.ctrl &= ~0x3F00                    # BDEC replaces CBP
        self.pending = None
        if data is not None:
            self.data = data & M32
        self.ctrl |= ctrl_set
        self.out += out
        k = self.bit >> 7                           # drop consumed qwords
        if k:
            del self.buf[:16 * k]
            self.bit -= 128 * k
        self._topup()
        self._pump_out()

    def _exec(self, v: int):
        op, fb = v >> 28, v & 0x3F
        if op == 0:                                 # BCLR
            self.buf.clear()
            self.bit = v & 0x7F
            return None, b"", 0
        if op == 9:                                 # SETTH
            self.th = (v & 0x1FF, (v >> 16) & 0x1FF)
            return None, b"", 0
        self.skip(fb)
        if op == 4:                                 # FDEC
            return self.peek(32), b"", 0
        if op == 3:                                 # VDEC
            return self._vdec((v >> 26) & 3), b"", 0
        if op == 5:                                 # SETIQ
            m = [0] * 64
            for k in range(64):
                m[ZIGZAG[k]] = self.get(8)
            self.iq[(v >> 27) & 1] = m
            return None, b"", 0
        if op == 6:                                 # SETVQ
            self.vq = [self.get(16) for _ in range(16)]
            return None, b"", 0
        if op == 2:                                 # BDEC
            return self._bdec(v)
        if op == 7:                                 # CSC
            return self._csc(v)
        raise VLCError(f"IPU command {op} not modelled")

    # ---- VDEC
    def _pct(self):
        return ((self.ctrl >> 24) & 7) or I_TYPE

    def _mb_type(self) -> tuple[int, int]:
        pct = self._pct()
        if pct == I_TYPE:
            c = self.peek(2)
            return (1, 1) if c >= 2 else (17, 2) if c == 1 else (-1, 0)
        if pct == P_TYPE:
            c = self.peek(6)
            return T.PMBtab0[c >> 3] if c >= 8 else (-1, 0) if c == 0 else T.PMBtab1[c]
        if pct == B_TYPE:
            c = self.peek(6)
            return T.BMBtab0[c >> 2] if c >= 8 else (-1, 0) if c == 0 else T.BMBtab1[c]
        return (1, 1) if self.peek(1) else (-1, 0)

    def _vdec(self, tbl: int) -> int:
        if tbl == 0:                                # macroblock_address_increment
            c = self.peek(11)
            if c >= 1024:
                val, ln = 1, 1
            elif c >= 128:
                val, ln = T.MBAtab1[c >> 6]
            elif c >= 24:
                val, ln = T.MBAtab2[c - 24]
            elif c == 8:                            # macroblock_escape
                self.bit += 11
                return 0x23 | (11 << 16)
            elif c == 15 and self.ctrl & (1 << 23):  # MPEG-1 stuffing
                self.bit += 11
                return 0x22 | (11 << 16)
            else:
                return 0
            if val < 0:
                return 0
            self.bit += ln
            return val | (ln << 16)
        if tbl == 1:                                # macroblock_type
            val, ln = self._mb_type()
            if val < 0 or ln == 0:
                return 0
            self.bit += ln
            return val | (ln << 16)
        if tbl == 2:                                # motion_code
            if self.peek(1):
                self.bit += 1
                return 1 << 16
            self._need(10)                          # leading '0' + the 9-bit lookahead below
            self.bit += 1                           # MSSG Get_motion_code: the leading 0 is consumed first
            c = self.peek(9)
            if c >= 64:
                val, ln = T.MVtab0[c >> 6]
            elif c >= 24:
                val, ln = T.MVtab1[c >> 3]
            elif c >= 12:
                val, ln = T.MVtab2[c - 12]
            else:
                self.bit -= 1
                return 0
            if val < 0:
                self.bit -= 1                       # invalid code: nothing consumed
                return 0
            self.bit += ln
            if self.get(1):
                val = -val
            return (val & 0xFFFF) | ((ln + 1) << 16)
        if not self.peek(1):                        # dmvector
            self.bit += 1
            return 1 << 16
        c = self.get(2)
        return ((-1 if c & 1 else 1) & 0xFFFF) | (2 << 16)

    # ---- BDEC
    def _cbp(self) -> int:
        c = self.peek(9)
        if c >= 128:
            val, ln = T.CBPtab0[c >> 4]
        elif c >= 8:
            val, ln = T.CBPtab1[c >> 1]
        elif c >= 1:
            val, ln = T.CBPtab2[c]
        else:
            raise VLCError("coded_block_pattern")
        if val < 0:
            raise VLCError("coded_block_pattern")
        self.bit += ln
        return val

    def _dc_diff(self, chroma: bool) -> int:
        c = self.peek(5)
        if not chroma:
            val, ln = T.DClumtab0[c] if c < 31 else T.DClumtab1[self.peek(9) - 0x1F0]
        else:
            val, ln = T.DCchromtab0[c] if c < 31 else T.DCchromtab1[self.peek(10) - 0x3E0]
        if val < 0:
            raise VLCError("dct_dc_size")
        self.bit += ln
        if val == 0:
            return 0
        d = self.get(val)
        if not d & (1 << (val - 1)):
            d -= (1 << val) - 1
        return d

    def _dct_tab(self, first: bool, b15: bool):
        code = self.peek(16)
        if code >= 16384 and not b15:
            return (T.DCTtabfirst if first else T.DCTtabnext)[(code >> 12) - 4]
        if code >= 1024:
            return (T.DCTtab0a if b15 else T.DCTtab0)[(code >> 8) - 4]
        if code >= 512:
            return (T.DCTtab1a if b15 else T.DCTtab1)[(code >> 6) - 8]
        if code >= 256:
            return T.DCTtab2[(code >> 4) - 16]
        if code >= 128:
            return T.DCTtab3[(code >> 3) - 16]
        if code >= 64:
            return T.DCTtab4[(code >> 2) - 16]
        if code >= 32:
            return T.DCTtab5[(code >> 1) - 16]
        if code >= 16:
            return T.DCTtab6[code - 16]
        raise VLCError("dct_coefficient")

    def _block(self, comp: int, intra: bool, qscale: int) -> list[int]:
        mpeg1 = bool(self.ctrl & (1 << 23))
        scan = ALTERNATE if self.ctrl & (1 << 20) and not mpeg1 else ZIGZAG
        b15 = intra and bool(self.ctrl & (1 << 21)) and not mpeg1
        w = self.iq[0 if intra else 1]
        blk = [0] * 64
        i = 0
        if intra:
            cc = 0 if comp < 4 else comp - 3
            self.dc_pred[cc] += self._dc_diff(cc != 0)
            blk[0] = self.dc_pred[cc] << (3 - (0 if mpeg1 else self._idp()))
            i = 1
        first = not intra
        while True:
            run, level, ln = self._dct_tab(first, b15)
            first = False
            self.bit += ln
            if run == 64:                           # end_of_block
                break
            if run == 65:                           # escape
                i += self.get(6)
                if mpeg1:
                    val = self.get(8)
                    if val == 0:
                        val = self.get(8)
                    elif val == 128:
                        val = self.get(8) - 256
                    elif val > 128:
                        val -= 256
                else:
                    val = self.get(12)
                    if not val & 2047:
                        raise VLCError("escape level 0")
                    if val >= 2048:
                        val -= 4096
                sign, val = val < 0, abs(val)
            else:
                i += run
                val, sign = level, bool(self.get(1))
            if i >= 64:
                raise VLCError("run past 64")
            j = scan[i]
            if mpeg1:
                val = (val * qscale * w[j]) >> 3 if intra else (((val << 1) + 1) * qscale * w[j]) >> 4
                if val:
                    val = (val - 1) | 1
            else:
                val = (val * qscale * w[j]) >> 4 if intra else (((val << 1) + 1) * qscale * w[j]) >> 5
            blk[j] = -val if sign else val
            i += 1
        if not mpeg1:                               # saturation + mismatch control
            s = 0
            for k in range(64):
                blk[k] = max(-2048, min(2047, blk[k]))
                s += blk[k]
            if not s & 1:
                blk[63] ^= 1
        else:
            for k in range(64):
                blk[k] = max(-2048, min(2047, blk[k]))
        return blk

    def _bdec(self, v: int):
        mbi, dcr, dt, qsc = (v >> 27) & 1, (v >> 26) & 1, (v >> 25) & 1, (v >> 16) & 0x1F
        mpeg1 = bool(self.ctrl & (1 << 23))
        if dcr:
            self.dc_pred = [1 << (7 + (0 if mpeg1 else self._idp()))] * 3
        qscale = qsc if mpeg1 else (NONLINEAR_Q[qsc] if self.ctrl & (1 << 22) else qsc << 1)
        cbp = 0x3F if mbi else self._cbp()
        y = [[0] * 16 for _ in range(16)]
        cb, cr = [0] * 64, [0] * 64
        for comp in range(6):
            if not cbp & (1 << (5 - comp)):
                continue
            pix = idct(self._block(comp, bool(mbi), qscale))
            if mbi:
                pix = [max(0, min(255, p)) for p in pix]
            else:
                pix = [max(-256, min(255, p)) for p in pix]
            if comp < 4:
                x0 = 8 * (comp & 1)
                for r in range(8):
                    row = (2 * r + (comp >> 1)) if dt else (r + 8 * (comp >> 1))
                    y[row][x0:x0 + 8] = pix[8 * r:8 * r + 8]
            else:
                (cb if comp == 4 else cr)[:] = pix
        vals = [p for row in y for p in row] + cb + cr
        out = b"".join((p & 0xFFFF).to_bytes(2, "little") for p in vals)
        return None, out, (cbp & 0x3F) << 8 if not mbi else 0x3F << 8

    # ---- CSC (RAW8 macroblocks in -> RGB32 / RGB16 out)
    def _csc(self, v: int):
        ofm, mbc = (v >> 27) & 1, v & 0x7FF
        if self.bit & 7:
            raise VLCError("CSC input not byte aligned")
        self._need(mbc * 384 * 8)
        th0, th1 = self.th
        out = bytearray()
        for _ in range(mbc):
            b0 = self.bit >> 3
            raw = self.buf[b0:b0 + 384]
            self.bit += 384 * 8
            for py in range(16):
                for px in range(16):
                    yy = raw[py * 16 + px]
                    ci = (py >> 1) * 8 + (px >> 1)
                    u, w = raw[256 + ci] - 128, raw[320 + ci] - 128
                    lum = 1.164 * max(0, yy - 16)
                    r = max(0, min(255, int(lum + 1.596 * w)))
                    g = max(0, min(255, int(lum - 0.391 * u - 0.813 * w)))
                    b = max(0, min(255, int(lum + 2.018 * u)))
                    if r < th0 and g < th0 and b < th0:
                        r = g = b = a = 0
                    else:
                        a = 0x40 if (r < th1 and g < th1 and b < th1) else 0x80
                    if ofm:
                        out += ((r >> 3) | (g >> 3) << 5 | (b >> 3) << 10 | (0x8000 if a else 0)).to_bytes(2, "little")
                    else:
                        out += bytes((r, g, b, a))
            k = self.bit >> 7
            if k:
                del self.buf[:16 * k]
                self.bit -= 128 * k
        return None, bytes(out), 0

    DMA_CH = {0x10008000: 0, 0x10009000: 1, 0x1000A000: 2, 0x1000C000: 5, 0x1000C400: 6, 0x1000C800: 7}

    def other_dma(self, key: int, v: int):
        """A Dn_CHCR write on a channel this model does not run: the interpreter treats it as finished instantly
        (Memory.read clears STR), so raise its D_STAT completion bit too."""
        ch = self.DMA_CH.get(key)
        if ch is not None and v & STR:
            self.dstat |= 1 << ch

    def summary(self) -> tuple:
        """End state compared between the original and the translated run (bitstream position, DMA, tables)."""
        return ("ipu", self.cmd_word, self.data, self.ctrl, self._bp_reg(), tuple(self.d3), tuple(self.d4),
                zlib.crc32(bytes(self.buf)), len(self.out), tuple(self.dc_pred), self.pending)


HANDLED = [(IPU_CMD, IPU_TOP + 0x10), (IPU_OUT, IPU_IN + 0x10), (D3, D3 + 0x40), (D4, D4 + 0x40), (D_STAT, D_STAT + 4),
           (D8, D8 + 0x90), (D9, D9 + 0x90)]


def handles(key: int) -> bool:
    return any(lo <= key < hi for lo, hi in HANDLED)
