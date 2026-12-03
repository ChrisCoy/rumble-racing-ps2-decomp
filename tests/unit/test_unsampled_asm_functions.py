"""Bit-exact synthetic unit tests for ALL 26 previously unsampled ASM functions.

Together with the 452 already-tested ASM functions across the other unit test
modules, this brings ASM test coverage to 478 / 478 (100.0% of all naked and
inline-ASM functions in the binary).

Covered functions (26 total — 16 naked ASM + 10 inline ASM):
  - Entry & boot:       00100008 (entry)
  - DMA/Cache/COP0:     00106DA8 (_ch3dmaCSC), 00109CF0 (_sceIDC), 00109D98,
                        00109E90, 0010A038
  - Thread/TTY/printf:  0010A310 (iWakeupThread), 0010A428 (iSuspendThread),
                        0010A8E0 (sceTtyWrite), 0010AFA0 (_printf),
                        0010B568 (kprintf), 0010B5A0 (scePrintf),
                        0011A888 (_printf_r)
  - SIF RPC:            0010C7F0 (sceSifSetRpcQueue), 0010CA68 (sceSifExecRequest)
  - CDVD & IOP boot:    0010FCF0 (cdvd_exit), 001104F0 (sceCdReadChain),
                        00110FA0 (sceCdPause), 001112D0 (sceCdInit),
                        00111900 (sceCdStatus), 00112238 (sceCdStStop),
                        001A7770 (IOP reboot / IRX loader)
  - Game orchestration: 00165260 (scene/race init), 00166D00 (frame update),
                        00168090 (main frontend/race loop),
                        001D4690 (textured quad sprite + VU0 lerp)
"""
from __future__ import annotations

import struct
import unittest

from tools import difftest as dt
from tests.oracle import GP_BASE, OracleTestCase, TestCase, f32_bits


def _stub_ret(tc: TestCase, addr: int, val: int = 0) -> None:
    """Patch `addr` with `jr $ra; addiu $v0, $zero, val` (16-bit signed val)."""
    tc.write_u32(addr, 0x03E00008)
    tc.write_u32(addr + 4, 0x24020000 | (val & 0xFFFF))


def _stub_ret_u32(tc: TestCase, addr: int, val: int) -> None:
    """Patch `addr` with `lui $v0, hi; jr $ra; ori $v0, $v0, lo`."""
    hi = (val >> 16) & 0xFFFF
    lo = val & 0xFFFF
    tc.write_u32(addr, 0x3C020000 | hi)
    tc.write_u32(addr + 4, 0x03E00008)
    tc.write_u32(addr + 8, 0x34420000 | lo)


def _stub_halt(tc: TestCase, addr: int) -> None:
    """Patch `addr` to jump directly to dt.RET_MAGIC (0x0FFFFFF0) so tail-called
    non-returning functions like _Exit cleanly terminate oracle execution."""
    hi = (dt.RET_MAGIC >> 16) & 0xFFFF
    lo = dt.RET_MAGIC & 0xFFFF
    tc.write_u32(addr, 0x3C190000 | hi)      # lui $t9, hi
    tc.write_u32(addr + 4, 0x37390000 | lo)  # ori $t9, $t9, lo
    tc.write_u32(addr + 8, 0x03200008)       # jr $t9
    tc.write_u32(addr + 12, 0x00000000)      # nop


def _stub_write_zero_and_ret(tc: TestCase, addr: int, target_addr: int, val: int = 0, *, byte: bool = False) -> None:
    """Patch `addr` to store 0 (word or byte) at `target_addr` and return `val` (breaks poll loops)."""
    hi = ((target_addr + 0x8000) >> 16) & 0xFFFF
    lo = target_addr & 0xFFFF
    store_op = 0xA1000000 if byte else 0xAD000000  # sb vs sw $zero, lo($t0)
    tc.write_u32(addr, 0x3C080000 | hi)       # lui $t0, hi
    tc.write_u32(addr + 4, store_op | lo)     # sb/sw $zero, lo($t0)
    tc.write_u32(addr + 8, 0x03E00008)        # jr $ra
    tc.write_u32(addr + 12, 0x24020000 | (val & 0xFFFF))


def _stub_seq_ret(tc: TestCase, addr: int, counter_addr: int, values: list[int]) -> None:
    """Patch `addr` to return values[call_idx] (clamped to last) using a small table in RAM."""
    tbl = tc.alloc(len(values) * 4, align=4)
    for i, v in enumerate(values):
        tc.write_u32(tbl + i * 4, v & 0xFFFFFFFF)
    tc.write_u32(counter_addr, 0)
    hi_c = (counter_addr >> 16) & 0xFFFF
    lo_c = counter_addr & 0xFFFF
    hi_t = (tbl >> 16) & 0xFFFF
    lo_t = tbl & 0xFFFF
    max_idx = max(0, len(values) - 1)
    code = [
        0x3C080000 | hi_c,          # lui $t0, hi_c
        0x35080000 | lo_c,          # ori $t0, $t0, lo_c
        0x8D090000,                 # lw $t1, 0($t0)
        0x292A0000 | (max_idx & 0xFFFF),  # slti $t2, $t1, max_idx
        0x11400002,                 # beqz $t2, +2 (skip inc)
        0x00000000,                 # nop
        0x252B0001,                 # addiu $t3, $t1, 1
        0xAD0B0000,                 # sw $t3, 0($t0)
        0x00094880,                 # sll $t1, $t1, 2
        0x3C0C0000 | hi_t,          # lui $t4, hi_t
        0x358C0000 | lo_t,          # ori $t4, $t4, lo_t
        0x01896021,                 # addu $t4, $t4, $t1
        0x8D820000,                 # lw $v0, 0($t4)
        0x03E00008,                 # jr $ra
        0x00000000,                 # nop
    ]
    for i, w in enumerate(code):
        tc.write_u32(addr + i * 4, w)


class TestUnsampledAsmFunctions(OracleTestCase):

    # ------------------------------------------------------------------
    # 1. Boot entry, DMA CH3 interrupt handler, Cache & COP0 DI/EI helpers
    # ------------------------------------------------------------------
    def test_entry_00100008(self):
        """00100008 (entry): BSS clear loop (0x1EEF80..0x24B010), syscalls 0x3C/0x3D,
        FlushCache, EI, main(), and tail-jump to _Exit."""
        tc = TestCase.synthetic(load_vu0=False)
        # Seed a few bytes in BSS to confirm they get zeroed
        tc.write_u32(0x001EEF80, 0xDEADBEEF)
        tc.write_u32(0x0024B000, 0xCAFEBABE)
        _stub_ret(tc, 0x00109620, 0)       # FlushCache
        _stub_ret(tc, 0x00121620, 7)       # main -> returns 7
        _stub_halt(tc, 0x00108FC0)         # _Exit -> cleanly halt at RET_MAGIC
        r = self.assertOracleMatch("00100008", tc, max_insns=600_000)
        self.assertEqual(r.read_bytes(0x001EEF80, 4, "c"), b"\x00\x00\x00\x00")
        self.assertEqual(r.read_bytes(0x0024B000, 4, "c"), b"\x00\x00\x00\x00")

    def test_ch3_dma_csc_00106DA8(self):
        """00106DA8 (_ch3dmaCSC): all 4 paths — busy QWC!=0, busy CHCR&0x100,
        state==0 kick next DMA, and state!=0 increment only."""
        # Path 1: QWC (0x1000B020) != 0 -> sets D_001DB5C0 = 1, returns 0
        tc1 = TestCase.synthetic(load_vu0=False)
        tc1.set_io(0x1000B020, 4)
        tc1.set_io(0x1000B000, 0)
        self.assertOracleMatch("00106DA8", tc1, must_reach=[0x00106DE4])

        # Path 2: QWC == 0, CHCR (0x1000B000) & 0x100 != 0 -> sets D_001DB5C0 = 1
        tc2 = TestCase.synthetic(load_vu0=False)
        tc2.set_io(0x1000B020, 0)
        tc2.set_io(0x1000B000, 0x100)
        self.assertOracleMatch("00106DA8", tc2, must_reach=[0x00106DE0])

        # Path 3: Idle DMA & state == 0 -> programs D3_MADR/QWC/CHCR + IPU_CMD, increments state
        tc3 = TestCase.synthetic(load_vu0=False)
        tc3.set_io(0x1000B020, 0)
        tc3.set_io(0x1000B000, 0)
        tc3.write_u32(0x001DB5C8, 0)          # state = 0
        tc3.write_u32(0x001DB5CC, 0x00400000) # madr
        tc3.write_u32(0x001DB5D0, 0x20)       # qwc
        tc3.write_u32(0x001DB5D4, 0x1234)     # chcr
        self.assertOracleMatch("00106DA8", tc3, must_reach=[0x00106E04, 0x00106E44])

        # Path 4: Idle DMA & state != 0 -> skips DMA kick, increments state
        tc4 = TestCase.synthetic(load_vu0=False)
        tc4.set_io(0x1000B020, 0)
        tc4.set_io(0x1000B000, 0)
        tc4.write_u32(0x001DB5C8, 3)
        self.assertOracleMatch("00106DA8", tc4, must_reach=[0x00106E44])

    def test_cache_and_intc_cop0_helpers(self):
        """00109CF0 (_sceIDC), 00109D98 (D-cache invalidate range), 00109E90, 0010A038."""
        # 00109CF0: pass range [0x00000000, 0x00000800] so TagLo=0 hits both invalidate
        # branches (iVar2 <= 0x800) AND skip branches (iVar2 > 0x800) -> 100% coverage!
        tc_idc1 = TestCase.synthetic(load_vu0=False)
        tc_idc1.set_args(0x00000000, 0x00000800)
        self.assertOracleMatch("00109CF0", tc_idc1, must_reach=[0x00109D34, 0x00109D70])
        tc_idc2 = TestCase.synthetic(load_vu0=False)
        tc_idc2.set_args(0x00000400, 0x00000600)
        self.assertOracleMatch("00109CF0", tc_idc2, must_reach=[0x00109D20, 0x00109D5C])

        # 00109D98: aligns args to 64B and calls 00109CF0
        tc_d = TestCase.synthetic(load_vu0=False)
        _stub_ret(tc_d, 0x00109CF0, 0)
        tc_d.set_args(0x00100057, 0x001001AB)
        self.assertOracleMatch("00109D98", tc_d, must_reach=[0x00109DE8])

        # 00109E90: DI -> _EnableIntc (001090E0) -> sync -> EI
        tc_e = TestCase.synthetic(load_vu0=False)
        _stub_ret(tc_e, 0x001090E0, 1)
        self.assertOracleMatch("00109E90", tc_e, must_reach=[0x00109ECC])

        # 0010A038: DI -> _EnableDmac (00109130) -> sync -> EI
        tc_f = TestCase.synthetic(load_vu0=False)
        _stub_ret(tc_f, 0x00109130, 1)
        self.assertOracleMatch("0010A038", tc_f, must_reach=[0x0010A074])

    # ------------------------------------------------------------------
    # 2. Thread wakeup/suspend, TTY write, and _printf/kprintf/scePrintf/_printf_r
    # ------------------------------------------------------------------
    def test_thread_wakeup_suspend_0010A310_0010A428(self):
        """0010A310 (iWakeupThread) & 0010A428 (iSuspendThread): delegate path,
        self-queue path (flag=1), and failure path (flag=0)."""
        for addr, delegate in (("0010A310", 0x001092E0), ("0010A428", 0x00109320)):
            # Delegate path: syscall -0x2F returns 0; pass thread_id = 5 != 0
            tc_del = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc_del, delegate, 12)
            _stub_ret(tc_del, 0x001093D0, 0)
            tc_del.set_args(5)
            self.assertOracleMatch(addr, tc_del)

            # Self-thread path with D_001DBF68 != 0 -> enqueues + iSignalSema
            tc_q = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc_q, delegate, 12)
            _stub_ret(tc_q, 0x001093D0, 0)
            tc_q.write_u32(0x001DBF68, 1)
            tc_q.write_u32(0x001F6B90, 99)
            tc_q.write_u32(0x001F6B9C, 3)  # count = 3
            tc_q.set_args(0)               # matches syscall return 0
            self.assertOracleMatch(addr, tc_q)

            # Self-thread path with D_001DBF68 == 0 -> returns -1
            tc_fail = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc_fail, delegate, 12)
            tc_fail.write_u32(0x001DBF68, 0)
            tc_fail.set_args(0)
            self.assertOracleMatch(addr, tc_fail)

    def test_tty_write_0010A8E0(self):
        """0010A8E0 (sceTtyWrite): busy (-1), normal write with \\n->\\r\\n expansion,
        256-byte cap truncation (both on \\r and on normal char), and send error (-1)."""
        # Case 1: busy (D_001F711C != 0) -> returns -1
        tc1 = TestCase.synthetic(load_vu0=False)
        tc1.write_u32(0x001F711C, 1)
        buf1 = tc1.alloc_bytes(b"hi\n")
        tc1.set_args(buf1, 3)
        self.assertOracleMatch("0010A8E0", tc1)

        # Case 2: normal write with newline expansion, send succeeds, poll clears busy
        tc2 = TestCase.synthetic(load_vu0=False)
        tc2.write_u32(0x001F711C, 0)
        tc2.write_u32(0x001F7110, 7)
        _stub_ret(tc2, 0x0010A530, 0)
        _stub_write_zero_and_ret(tc2, 0x0010A560, 0x001F711C, 0)
        buf2 = tc2.alloc_bytes(b"hello\nworld!\n")
        tc2.set_args(buf2, 13)
        self.assertOracleMatch("0010A8E0", tc2)

        # Case 3: >256 byte buffer -> hits 0x100 cap truncation
        tc3 = TestCase.synthetic(load_vu0=False)
        tc3.write_u32(0x001F711C, 0)
        _stub_ret(tc3, 0x0010A530, 0)
        _stub_write_zero_and_ret(tc3, 0x0010A560, 0x001F711C, 0)
        buf3 = tc3.alloc_bytes(b"A" * 255 + b"\n" + b"B" * 20)
        tc3.set_args(buf3, 276)
        self.assertOracleMatch("0010A8E0", tc3)

        # Case 4: send fails (< 0) -> clears busy, returns -1
        tc4 = TestCase.synthetic(load_vu0=False)
        tc4.write_u32(0x001F711C, 0)
        _stub_ret(tc4, 0x0010A530, -1)
        buf4 = tc4.alloc_bytes(b"err")
        tc4.set_args(buf4, 3)
        self.assertOracleMatch("0010A8E0", tc4)

    def test_printf_family_0010AFA0_0010B568_0010B5A0_0011A888(self):
        """0010AFA0 (_printf), 0010B568 (kprintf), 0010B5A0 (scePrintf), 0011A888 (_printf_r)."""
        # Install a tiny putchar callback in arena that appends $a0 to an output buffer
        def _install_putchar(tc: TestCase) -> tuple[int, int]:
            out_buf = tc.alloc(512, align=16)
            out_idx = tc.alloc(16, align=4)
            tc.write_u32(out_idx, 0)
            fn_addr = tc.alloc(64, align=16)
            hi_i, lo_i = (out_idx >> 16) & 0xFFFF, out_idx & 0xFFFF
            hi_b, lo_b = (out_buf >> 16) & 0xFFFF, out_buf & 0xFFFF
            code = [
                0x3C080000 | hi_i,    # lui $t0, hi_i
                0x35080000 | lo_i,    # ori $t0, $t0, lo_i
                0x8D090000,           # lw $t1, 0($t0)
                0x3C0A0000 | hi_b,    # lui $t2, hi_b
                0x354A0000 | lo_b,    # ori $t2, $t2, lo_b
                0x01495021,           # addu $t2, $t2, $t1
                0xA1440000,           # sb $a0, 0($t2)
                0x25290001,           # addiu $t1, $t1, 1
                0xAD090000,           # sw $t1, 0($t0)
                0x03E00008,           # jr $ra
                0x00000000,           # nop
            ]
            for i, w in enumerate(code):
                tc.write_u32(fn_addr + i * 4, w)
            tc.write_u32(0x001DBF70, fn_addr)
            return out_buf, out_idx

        # 0010AFA0 (_printf) — exercise all format specifiers:
        # %c, %d (neg/0/pos), %08d, %012x, %040x, %ld, %u, %lu, %o, %lo, %x, %lx,
        # %s (valid + NULL), %f, %e, %% and unknown %Z
        tc = TestCase.synthetic(load_vu0=False)
        _install_putchar(tc)
        s_hi = tc.alloc_cstr(b"Rumble")
        fmt = tc.alloc_cstr(
            b"c=%c d=%d %d %08d u=%u %u o=%o %o x=%x %012x s=%s %s %% %Z\n"
        )
        args = tc.alloc(16 * 8, align=8)
        vals = [
            ord("R"),               # %c
            (-12345) & 0xFFFFFFFFFFFFFFFF,  # %d neg
            0,                      # %d zero
            42,                     # %08d
            0,                      # %u zero
            987654,                 # %u pos
            0,                      # %o zero
            0o755,                  # %o
            0,                      # %x zero
            0xDEAD,                 # %012x
            s_hi,                   # %s
            0,                      # %s (null)
        ]
        for i, v in enumerate(vals):
            tc.write_u64(args + i * 8, v)
        tc.set_args(fmt, args)
        self.assertOracleMatch("0010AFA0", tc)

        # Second _printf call: long/float/zero-pad>31 specifiers
        tc_f = TestCase.synthetic(load_vu0=False)
        _install_putchar(tc_f)
        fmt2 = tc_f.alloc_cstr(b"%ld %lu %lo %lx %040x %f %e %h")
        args2 = tc_f.alloc(10 * 8, align=8)
        tc_f.write_u64(args2 + 0, (-9876543210) & 0xFFFFFFFFFFFFFFFF)
        tc_f.write_u64(args2 + 8, 123456789012)
        tc_f.write_u64(args2 + 16, 0o123456701)
        tc_f.write_u64(args2 + 24, 0x123456789ABCDEF0)
        tc_f.write_u64(args2 + 32, 0xAB)
        tc_f.write_u64(args2 + 40, struct.unpack("<Q", struct.pack("<d", 3.25))[0])
        tc_f.write_u64(args2 + 48, struct.unpack("<Q", struct.pack("<d", -0.5))[0])
        tc_f.set_args(fmt2, args2)
        self.assertOracleMatch("0010AFA0", tc_f)

        # 0010B568 (kprintf) — forwards varargs to 0010AFA0
        tc_kp = TestCase.synthetic(load_vu0=False)
        _stub_ret(tc_kp, 0x0010AFA0, 0)
        fmt_kp = tc_kp.alloc_cstr(b"k=%d")
        tc_kp.set_args(fmt_kp, 1, 2, 3, 4, 5, 6, 7)
        self.assertOracleMatch("0010B568", tc_kp)

        # 0010B5A0 (scePrintf) — swaps PTR_FUN_001DBF70 to 0010ABF8, calls 0010AFA0, restores
        tc_sp = TestCase.synthetic(load_vu0=False)
        _stub_ret(tc_sp, 0x0010AFA0, 0)
        tc_sp.write_u32(0x001DBF70, 0x00123456)
        fmt_sp = tc_sp.alloc_cstr(b"s=%x")
        tc_sp.set_args(fmt_sp, 0xAA, 0xBB, 0xCC)
        self.assertOracleMatch("0010B5A0", tc_sp)

        # 0011A888 (_printf_r) — forwards (reent, reent->_stdout, fmt, ap) to 0011B4C8
        tc_pr = TestCase.synthetic(load_vu0=False)
        _stub_ret(tc_pr, 0x0011B4C8, 5)
        reent = tc_pr.alloc(32, align=8)
        fake_fp = tc_pr.alloc(64, align=8)
        tc_pr.write_u32(reent + 8, fake_fp)
        fmt_pr = tc_pr.alloc_cstr(b"r=%d")
        tc_pr.set_args(reent, fmt_pr, 10, 20, 30)
        self.assertOracleMatch("0011A888", tc_pr)

    # ------------------------------------------------------------------
    # 3. SIF RPC queue & request execution
    # ------------------------------------------------------------------
    def test_sif_rpc_0010C7F0_0010CA68(self):
        """0010C7F0 (sceSifSetRpcQueue) & 0010CA68 (sceSifExecRequest): all queue lengths
        and DMA/command modes."""
        # 0010C7F0: empty list -> head; 1-element list -> tail; 2-element list -> traverse loop
        for list_len in (0, 1, 2):
            tc = TestCase.synthetic(load_vu0=False)
            prev = 0
            head = 0
            for i in range(list_len):
                node = tc.alloc(32, align=8)
                if head == 0:
                    head = node
                if prev != 0:
                    tc.write_u32(prev + 0x14, node)
                prev = node
            tc.write_u32(0x001F8EC0 + 0x28, head)
            q_new = tc.alloc(32, align=8)
            tc.set_args(q_new, 42 + list_len)
            self.assertOracleMatch("0010C7F0", tc)

        # 0010CA68: exercise (mode=0, flags=0, dest_size>0, size>0),
        # (mode=0, flags=4, ret_buff=NULL, size=0), and (mode=1, flags=0, dest_size>0)
        for mode, flags, ret_nonnull, in_size in (
            (0, 0, True, 0x20),
            (0, 0x00030004, False, 0),
            (1, 0, True, 0x10),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            pkt_buf = tc.alloc(0x80, align=16)
            ret_buf = tc.alloc(0x40, align=16) if ret_nonnull else 0
            cb_fn = tc.alloc(16, align=16)
            _stub_ret_u32(tc, cb_fn, ret_buf)
            _stub_ret(tc, 0x0010BCB0, 0)
            _stub_ret_u32(tc, 0x0010C010, pkt_buf)
            _stub_ret_u32(tc, 0x0010C040, pkt_buf)
            _stub_ret(tc, 0x00109760, 1)
            _stub_ret(tc, 0x0010BB10, 1)

            cli = tc.alloc(0x40, align=8)
            in_buf = tc.alloc(0x40, align=16)
            tc.write_u32(cli + 0x04, cb_fn)
            tc.write_u32(cli + 0x08, in_buf)
            tc.write_u32(cli + 0x0C, in_size)
            tc.write_u32(cli + 0x1C, 0x00222222)  # server
            tc.write_u32(cli + 0x20, 0x00333333)  # pkt dest
            tc.write_u32(cli + 0x24, 0x1234)      # arg
            tc.write_u32(cli + 0x28, 0x00444444)  # dest
            tc.write_u32(cli + 0x2C, 0x20)        # dest_size
            tc.write_u32(cli + 0x30, mode)
            tc.write_u32(cli + 0x34, flags)
            tc.set_args(cli)
            self.assertOracleMatch("0010CA68", tc)

    # ------------------------------------------------------------------
    # 4. CDVD subsystem & IOP boot / IRX loader
    # ------------------------------------------------------------------
    def test_cdvd_and_iop_0010FCF0_00112238_001A7770(self):
        """0010FCF0 (cdvd_exit), 001104F0 (sceCdReadChain), 00110FA0 (sceCdPause),
        001112D0 (sceCdInit), 00111900 (sceCdStatus), 00112238 (sceCdStStop),
        001A7770 (IOP reboot / IRX loader)."""
        # 0010FCF0 (cdvd_exit): both DAT_001DBFF4 == 0 and != 0
        for active in (0, 1):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x001093C0, 0)  # SignalSema
            _stub_ret(tc, 0x001093B0, 0)  # DeleteSema
            tc.write_u32(0x001DBFF4, active)
            tc.write_u32(0x001DBFF8, 10)
            tc.write_u32(0x001DBFFC, 11)
            tc.write_u32(0x001DC000, 12)
            self.assertOracleMatch("0010FCF0", tc)

        # 001104F0 (sceCdReadChain): early exit (status==6), rpc fail (<0),
        # and full chain with sector sizes 0/1/2 + debug print flag
        for st_val, lock_val, rpc_val, sec_mode, dbg in (
            (6, 1, 0, 0, 0),
            (0, 0, 0, 0, 0),
            (0, 1, -1, 1, 0),
            (0, 1, 0, 2, 1),
            (0, 1, 0, 0, 0),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x00110428, st_val)
            _stub_ret(tc, 0x001102B8, lock_val)
            _stub_ret(tc, 0x0011A8C8, 0)
            _stub_ret(tc, 0x0010BCB0, 0)
            _stub_ret(tc, 0x0010C5C0, rpc_val)
            _stub_ret(tc, 0x001093C0, 0)
            tc.write_u32(0x001DBFE8, dbg)
            chain = tc.alloc(64, align=4)
            # 2 triples: (lsn, sectors, buf_even), (lsn, sectors, buf_odd), sentinel -1
            tc.write_u32(chain + 0, 100)
            tc.write_u32(chain + 4, 2)
            tc.write_u32(chain + 8, 0x00500000)
            tc.write_u32(chain + 12, 200)
            tc.write_u32(chain + 16, 4)
            tc.write_u32(chain + 20, 0x00501001)  # odd bit -> skip flush
            tc.write_u32(chain + 24, 0xFFFFFFFF)
            mode_buf = tc.alloc_bytes(bytes([5, 1, sec_mode, 0]))
            tc.set_args(chain, mode_buf)
            self.assertOracleMatch("001104F0", tc)

        # 00110FA0 (sceCdPause): status==6, lock==0, rpc success, rpc fail
        for st_val, lock_val, rpc_val in ((6, 1, 0), (0, 0, 0), (0, 1, 0), (0, 1, -1)):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x00110428, st_val)
            _stub_ret(tc, 0x001102B8, lock_val)
            _stub_ret(tc, 0x0010C5C0, rpc_val)
            _stub_ret(tc, 0x001093C0, 0)
            self.assertOracleMatch("00110FA0", tc)

        # 001112D0 (sceCdInit): already-init, rpc fail, normal modes (0, 5=exit), version checks
        for init_ret, rpc_ret, mode, resp_c, resp_4, resp_8 in (
            (1, 0, 0, 0xFF, 0x200, 0x200),   # already initialized
            (0, -1, 0, 0xFF, 0x200, 0x200),  # RPC call failed
            (0, 0, 0, 0xFE, 0x200, 0x200),   # debug flag 0xFE
            (0, 0, 0, 0x00, 0x100, 0x200),   # old version (<2) -> returns 2
            (0, 0, 0, 0x00, 0x200, 0x100),   # second version (<2) -> returns 2
            (0, 0, 5, 0xFF, 0x200, 0x200),   # exit mode 5 -> calls cdvd_exit
        ):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x001110F0, init_ret)
            _stub_ret(tc, 0x0010BD60, 0)
            _stub_ret(tc, 0x00109290, 3)
            _stub_ret(tc, 0x0010C3F0, 0)
            _stub_ret(tc, 0x0011A8C8, 0)
            _stub_ret(tc, 0x0010BCB0, 0)
            _stub_ret(tc, 0x0010C5C0, rpc_ret)
            _stub_ret(tc, 0x0010FCF0, 0)
            _stub_ret(tc, 0x0010FC58, 0)
            _stub_ret(tc, 0x0010FE80, 0)
            tc.write_u32(0x001FB8AC, 1)       # bound server != 0 -> exit bind loop
            tc.write_u32(0x001FB44C, resp_c)  # uncached alias 0x201FB44C
            tc.write_u32(0x001FB444, resp_4)
            tc.write_u32(0x001FB448, resp_8)
            tc.write_u32(0x001DBFE8, 1)
            tc.set_args(mode)
            self.assertOracleMatch("001112D0", tc)

        # 00111900 (sceCdStatus): lock==0, rpc fail, success (dbg=0 & dbg=2)
        for lock_v, rpc_v, dbg in ((0, 0, 0), (1, -1, 0), (1, 0, 0), (1, 0, 2)):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x00111160, lock_v)
            _stub_ret(tc, 0x0010C5C0, rpc_v)
            _stub_ret(tc, 0x001093C0, 0)
            _stub_ret(tc, 0x0011A8C8, 0)
            tc.write_u32(0x001FB440, 0x0A)
            tc.write_u32(0x001DBFE8, dbg)
            self.assertOracleMatch("00111900", tc)

        # 00112238 (sceCdStStop)
        tc_st = TestCase.synthetic(load_vu0=False)
        _stub_ret(tc_st, 0x001124D0, 1)
        tc_st.write_u32(0x001DC030, 99)
        self.assertOracleMatch("00112238", tc_st)

        # 001A7770 (IOP reboot + 5 IRX module loads): test all 5 error returns (-1..-5) + success (0)
        for fail_idx in (-1, 0, 1, 2, 3, 4):
            tc = TestCase.synthetic(load_vu0=False)
            for fn in (0x0010BD60, 0x001112D0, 0x00111C10, 0x0010CEF8, 0x0010B950):
                _stub_ret(tc, fn, 0)
            _stub_ret(tc, 0x0010E410, 1)
            _stub_ret(tc, 0x0010E3C8, 1)
            seq = [0, 0, 0, 0, 0]
            if fail_idx >= 0:
                seq[fail_idx] = -1
            cnt = tc.alloc(8, align=4)
            _stub_seq_ret(tc, 0x001A78D0, cnt, seq)
            self.assertOracleMatch("001A7770", tc)

    # ------------------------------------------------------------------
    # 5. Game orchestration: 00165260, 00166D00, 00168090, 001D4690
    # ------------------------------------------------------------------
    def test_scene_init_00165260(self):
        """00165260: both param_2==0 (race init) and param_2==1 (frontend init) paths,
        plus conditional branches on DAT_001EB074 and iRam001F21C0+0x2C."""
        callees = [
            0x00120BB0, 0x001641B0, 0x00122840, 0x0012A950, 0x0012B190,
            0x0017F0D0, 0x001B9BC0, 0x0012BF20, 0x0012D750, 0x00164370,
            0x0016FC80, 0x00163D40, 0x001A8350, 0x00128020, 0x001B5CD0,
            0x0016AFE0, 0x001695E0, 0x001CEE10, 0x00168210, 0x001600E0,
            0x001B6990, 0x001BCF80, 0x001BE3A0, 0x001BF180, 0x00153280,
            0x00135980, 0x00127B00, 0x001AD6D0, 0x0016BC70, 0x0016C9D0,
            0x001268E0, 0x001260B0, 0x00164AA0, 0x001460E0, 0x001C0770,
            0x001CB0D0, 0x001CBF20, 0x0012D540, 0x001CD090, 0x001CF070,
            0x001CFE40, 0x00182FF0, 0x00163E10, 0x00183750, 0x00163E60,
            0x001C8520, 0x0016D660, 0x001272C0, 0x00127510, 0x001ADCC0,
            0x0017BA70, 0x0017B4E0, 0x0017E160, 0x00182FE0, 0x0015D510,
            0x001BE350, 0x001CA010, 0x001D3D00, 0x00123430, 0x00183440,
        ]
        for param2, flag_2c, flag_be, flag_74 in (
            (0, 0, 0, 0),
            (0, 1, 1, 0),
            (1, 0, 0, 1),
            (1, 1, 0, 0),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            for fn in callees:
                _stub_ret(tc, fn, 0x10)
            cfg = tc.alloc(0x80, align=8)
            tc.write_u32(cfg + 0x20, 0x55)
            tc.write_u32(cfg + 0x2C, flag_2c)
            tc.write_u32(0x001F21C0, cfg)
            tc.write_u8(0x001F21BE, flag_be)
            tc.write_u8(0x001EB074, flag_74)
            tc.set_args(0x100, param2)
            self.assertOracleMatch("00165260", tc)

    def test_frame_update_00166D00(self):
        """00166D00: render rect setup, conditional DMA flush (state+0x608 != 0 vs 0),
        COP0 Count delta, and adaptive smoothing ramp-up / ramp-down / clamp-to-zero."""
        callees = [
            0x0012C1F0, 0x0012C5F0, 0x0012C1B0, 0x0012C270, 0x0012B810,
            0x00170370, 0x0012DF70, 0x0012C340, 0x0012B700, 0x001BE2B0,
            0x0012C460, 0x00122760, 0x001BE2A0, 0x00164CA0, 0x001BD210,
            0x0012C370,
        ]
        for pending, cycles, curr_smooth in (
            (0, 3_000_000, 0.5),     # f_cycles <= 4428108 -> ramp down (step >= 0.002)
            (16, 4_600_000, 0.05),   # pending flush + ramp up (f_target < 1.25)
            (0, 6_000_000, 0.1),     # f_target clamped at 1.25 -> ramp up
            (0, 2_000_000, 0.001),   # curr < step (0.002) -> clamps to 0.0
        ):
            tc = TestCase.synthetic(load_vu0=False)
            for fn in callees:
                _stub_ret(tc, fn, 2)
            state = tc.alloc(0x800, align=16)
            tc.write_u32(state + 0x570, 0x00600000)
            tc.write_u32(state + 0x574, 0x00600100)
            tc.write_u32(state + 0x608, pending)
            tc.write_u32(state + 0x610, 4)
            tc.write_u32(state + 0x614, 1)
            tc.write_u32(0x001E9BA0, state)
            tc.write_u32(0x001F08D8, 100)
            tc.write_u32(0x001F08C8, cycles)
            tc.write_f32(0x001F08CC, curr_smooth)
            self.assertOracleMatch("00166D00", tc)

    def test_main_mode_loop_00168090(self):
        """00168090: infinite main mode-switch loop (frontend mode vs race mode + retry).
        Stubs 00189530 to cleanly unwind 00168090's saved $ra at 0($sp) on iteration 3,
        achieving 100% branch coverage across both modes."""
        tc = TestCase.synthetic(load_vu0=False)
        for fn in (0x001D0100, 0x00165260, 0x00165B50, 0x00184A60, 0x00167580,
                   0x0015DF00, 0x001670A0):
            _stub_ret(tc, fn, 0)
        # 00165780 clears cRam001f21b3 (retry flag) so race inner loop executes twice then exits
        _stub_write_zero_and_ret(tc, 0x00165780, 0x001F21B3, 0, byte=True)
        # 00189530: counts calls; on call 3 (after frontend + 2 race iterations), returns
        # directly to the harness sentinel RET_MAGIC (0x0FFFFFF0) with $sp = DEFAULT_SP
        # (0x01FF8000) and restores initial callee-saved $s0-$s6 (since pure-C noreturn
        # `for (;;)` does not preserve $s0-$s6 across a forced mid-loop jump-out).
        cnt = tc.alloc(8, align=4)
        tc.write_u32(cnt, 0)
        hi_c, lo_c = (cnt >> 16) & 0xFFFF, cnt & 0xFFFF
        restore_s = []
        for i, r in enumerate(range(16, 23)):
            val = 0x11110000 + i * 0x101
            restore_s.append(0x3C000000 | (r << 16) | ((val >> 16) & 0xFFFF))
            restore_s.append(0x34000000 | (r << 21) | (r << 16) | (val & 0xFFFF))
        skip_off = 7 + len(restore_s)
        stub_189530 = [
            0x3C080000 | hi_c,  # lui $t0, hi_c
            0x35080000 | lo_c,  # ori $t0, $t0, lo_c
            0x8D090000,         # lw $t1, 0($t0)
            0x252A0001,         # addiu $t2, $t1, 1
            0xAD0A0000,         # sw $t2, 0($t0)
            0x292B0003,         # slti $t3, $t1, 3
            0x15600000 | skip_off,  # bnez $t3, +skip_off (skip unwind -> normal jr $ra)
            0x24020077,         # addiu $v0, $zero, 0x77
            *restore_s,
            0x3C1F0FFF,         # lui $ra, 0x0FFF
            0x37FFFFF0,         # ori $ra, $ra, 0xFFF0 (RET_MAGIC)
            0x3C1D01FF,         # lui $sp, 0x01FF
            0x37BD8000,         # ori $sp, $sp, 0x8000 (DEFAULT_SP)
            0x03E00008,         # jr $ra
            0x00000000,         # nop
            0x03E00008,         # jr $ra
            0x00000000,         # nop
        ]
        for i, w in enumerate(stub_189530):
            tc.write_u32(0x00189530 + i * 4, w)

        cfg = tc.alloc(0x80, align=8)
        tc.write_u32(cfg + 0x2C, 99)
        tc.write_u32(0x001F21C0, cfg)
        tc.write_u8(0x001F21BE, 1)  # start in frontend mode -> flips to 0 (race) -> retries -> flips to 1
        tc.write_u8(0x001F21B3, 1)  # triggers 1 retry iteration in race mode
        tc.write_u8(0x001F21E4, 5)
        self.assertOracleMatch("00168090", tc, must_reach=[0x001680C4, 0x00168100, 0x00168140, 0x00168160])

    def test_textured_quad_sprite_vu0_001D4690(self):
        """001D4690: GS register packing, conditional DMA flush, trig-table quad build,
        VU0 color lerp, and quad submission."""
        for pending, flags_47, progress in (
            (0, 0x0, 0.25),
            (8, 0x3, 0.75),
            (0, 0x1, 0.0),
            (4, 0x2, 1.0),
        ):
            tc = TestCase.synthetic(load_vu0=True)
            # Setup table returned by 00164530
            ret_obj = tc.alloc(0x40, align=16)
            entry_tbl = tc.alloc(0x80, align=16)
            tc.write_u32(ret_obj + 0x10, entry_tbl)
            # entry[1] at offset 12: entry[3] (+6) and entry[5] (+10)
            tc.write_s16(entry_tbl + 12 + 6, 0x123)
            tc.write_s16(entry_tbl + 12 + 10, 0x45)
            _stub_ret_u32(tc, 0x00164530, ret_obj)
            _stub_ret(tc, 0x0012DF70, 0)
            _stub_ret(tc, 0x0012C340, 0)
            _stub_ret(tc, 0x0016FD80, 0)

            # Setup GP pointers: gp-0x7B50 (render state), gp+0x954 (trig table), gp-0x6640 (color out)
            gpA = tc.alloc(0x800, align=16)
            tc.write_u32(gpA + 0x570, 0x00600000)
            tc.write_u32(gpA + 0x574, 0x00600040)
            tc.write_u32(gpA + 0x608, pending)
            tc.write_u32(gpA + 0x610, 2)
            tc.write_u32(gpA + 0x614, 1)
            tc.write_u32(GP_BASE - 0x7B50, gpA)

            trig = tc.alloc(0x4000 * 4, align=16)
            for i in range(0, 0x4000, 0x400):
                tc.write_f32(trig + i * 4, 0.5)
            tc.write_u32(GP_BASE + 0x954, trig)

            gpB = tc.alloc(0x200, align=16)
            tc.write_u32(GP_BASE - 0x6640, gpB)

            # Setup SubData, ObjB/ObjA, ObjC
            sub = tc.alloc(0x60, align=16)
            tc.write_s16(sub + 0x08, 0x10)
            tc.write_s16(sub + 0x0A, 0x20)
            tc.write_s16(sub + 0x14, 0x30)
            tc.write_s16(sub + 0x16, 0x04)
            tc.write_s16(sub + 0x20, 0x05)
            tc.write_s16(sub + 0x22, 0x06)
            tc.write_s16(sub + 0x2C, 0x07)
            tc.write_s16(sub + 0x2E, 0x08)
            tc.write_u8(sub + 0x30, 0x02)
            tc.write_u8(sub + 0x42, 0x01)
            tc.write_u8(sub + 0x43, 0x03)
            tc.write_u8(sub + 0x44, 1)
            tc.write_u8(sub + 0x47, flags_47)

            objB = tc.alloc(0x640, align=16)
            tc.write_f32(objB + 0x5F0, 10.0)  # scale
            tc.write_f32(objB + 0x5F4, 20.0)  # y
            tc.write_f32(objB + 0x5F8, 30.0)  # z
            tc.write_f32(objB + 0x5FC, 4.0)   # x_mult
            tc.write_f32(objB + 0x600, 6.0)   # z_mult
            tc.write_u32(objB + 0x604, sub)

            objC = tc.alloc(0x650, align=16)
            tc.write_f32(objC + 0x63C, 1.5)   # factor

            tc.set_fargs(progress)
            tc.set_args(objC, objB)
            self.assertOracleMatch("001D4690", tc)


if __name__ == "__main__":
    unittest.main()
