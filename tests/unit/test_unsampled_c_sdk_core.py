"""Bit-exact synthetic unit tests for ALL 47 remaining SDK core pure-C functions
(00101270..0010AE38): GS store image, MPEG extensions/RAW8/CSC2/getpic, POSIX stubs,
kernel sync barriers, thread init/rotate, DECI2 socket calls, TTY handler/read/putchar,
and soft-float itof/printfloat.

Functions tested (47 total):
  - GS / MPEG / DMA:   00101270 (sceGsExecStoreImage), 00105DC0 (_quantMatrixExtension),
                       00105E70 (_pictureDisplayExtension), 00105F60 (_copyrightExtension),
                       00106628 (_cpr8), 00106E60 (_doCSC2), 00107490 (sceMpegGetPicture),
                       001074D8 (sceMpegGetPictureRAW8), 00107520 (sceMpegGetPictureRAW8xy),
                       00107588 (sceMpegGetDecodeMode), 00107870 (_getpic)
  - POSIX / libc IO:   001098C0 (write), 00109940 (read), 001099B8, 001099E0,
                       001099F0, 00109AA8, 00109AD0 (kill), 00109AF8, 00109B20,
                       00109B48 (putnum)
  - Kernel / Thread:   0010A0A0, 0010A0C0, 0010A0E0, 0010A100, 0010A120, 0010A140,
                       0010A160 (topThread), 0010A238 (InitThread),
                       0010A3A8 (iRotateThreadReadyQueue)
  - DECI2 / TTY:       0010A508 (sceDeci2Close), 0010A530 (sceDeci2ReqSend),
                       0010A560 (sceDeci2Poll), 0010A588 (sceDeci2ExRecv),
                       0010A5C0 (sceDeci2ExSend), 0010A5F8 (sceDeci2ExReqSend),
                       0010A628 (sceDeci2ExLock), 0010A650 (sceDeci2ExUnLock),
                       0010A678 (kputs), 0010A6C8 (QueuePeekWriteDone),
                       0010A748 (sceTtyHandler), 0010AA30 (sceTtyRead),
                       0010ABC0 (kputchar), 0010ABF8 (deci2Putchar),
                       0010ACA8 (serialPutchar)
  - Kernel printf fp:  0010AD70 (itof), 0010AE38 (printfloat)
"""
from __future__ import annotations

import struct
import unittest

from tools import difftest as dt
from tests.oracle import OracleTestCase, TestCase, f64_bits, run_oracle


def _stub_ret(tc: TestCase, addr: int, val: int = 0) -> None:
    tc.write_u32(addr, 0x03E00008)
    tc.write_u32(addr + 4, 0x24020000 | (val & 0xFFFF))


def _stub_ret_u32(tc: TestCase, addr: int, val: int) -> None:
    tc.write_u32(addr, 0x3C020000 | ((val >> 16) & 0xFFFF))
    tc.write_u32(addr + 4, 0x03E00008)
    tc.write_u32(addr + 8, 0x34420000 | (val & 0xFFFF))


def _stub_seq_ret(tc: TestCase, addr: int, counter_addr: int, values: list[int]) -> None:
    tbl = tc.alloc(len(values) * 4, align=4)
    for i, v in enumerate(values):
        tc.write_u32(tbl + i * 4, v & 0xFFFFFFFF)
    tc.write_u32(counter_addr, 0)
    hi_c, lo_c = (counter_addr >> 16) & 0xFFFF, counter_addr & 0xFFFF
    hi_t, lo_t = (tbl >> 16) & 0xFFFF, tbl & 0xFFFF
    max_idx = max(0, len(values) - 1)
    code = [
        0x3C080000 | hi_c, 0x35080000 | lo_c, 0x8D090000,
        0x292A0000 | (max_idx & 0xFFFF), 0x11400002, 0x00000000,
        0x252B0001, 0xAD0B0000, 0x00094880,
        0x3C0C0000 | hi_t, 0x358C0000 | lo_t, 0x01896021,
        0x8D820000, 0x03E00008, 0x00000000,
    ]
    for i, w in enumerate(code):
        tc.write_u32(addr + i * 4, w)


def _stub_write_u32_and_ret(tc: TestCase, addr: int, target_addr: int, write_val: int, ret_val: int = 0) -> None:
    hi = ((target_addr + 0x8000) >> 16) & 0xFFFF
    lo = target_addr & 0xFFFF
    tc.write_u32(addr + 0, 0x3C080000 | hi)
    tc.write_u32(addr + 4, 0x24090000 | (write_val & 0xFFFF))
    tc.write_u32(addr + 8, 0xAD090000 | lo)
    tc.write_u32(addr + 12, 0x03E00008)
    tc.write_u32(addr + 16, 0x24020000 | (ret_val & 0xFFFF))


class TestUnsampledCSdkCore(OracleTestCase):

    # ------------------------------------------------------------------
    # 1. GS Store Image & MPEG / DMA helpers
    # ------------------------------------------------------------------
    def test_gs_exec_store_image_00101270(self):
        """00101270 (sceGsExecStoreImage): all PSM modes (0, 1, 2, 0x13, 0x14, default),
        aligned & unaligned remainder paths, and SPR vs main RAM addresses."""
        for psm, rrx, rry, use_spr in (
            (0x00, 16, 4, False),   # 32-bit aligned (num_qwc>0, rem_qwc==0, rem_bytes==0)
            (0x01, 16, 8, False),   # 24-bit aligned (16*8*3 = 384B = 24 qwc)
            (0x02, 16, 4, False),   # 16-bit aligned (16*4*2 = 128B = 8 qwc)
            (0x13, 16, 8, False),   # 8-bit aligned  (16*8*1 = 128B = 8 qwc)
            (0x14, 16, 16, False),  # 4-bit aligned  (16*16/2 = 128B = 8 qwc)
            (0x00, 8, 4, True),     # SPR address path (0x7000xxxx)
            (0x3F, 4, 4, False),    # psm >= 0x3B fallback
        ):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x001096C0, 0x100)
            _stub_ret(tc, 0x001096E0, 0)
            _stub_ret(tc, 0x0011A8C8, 0)
            # Hardware registers ready immediately (no spin):
            # DMAC CH1 CHCR bit 8 clear, GS_CSR bit 1 set (FINISH), VIF1_STAT FIFO count != 0
            tc.set_io(0x10009000, 0)
            tc.set_io(0x12001000, 2)
            tc.set_io(0x10003C00, 0x01000000)
            env = 0x70000100 if use_spr else tc.alloc(0x80, align=16)
            img = 0x70000400 if use_spr else tc.alloc(0x400, align=16)
            tc.write_u64(env + 0x20, (psm & 0x3F) << 24)
            tc.write_u64(env + 0x40, (rrx & 0xFFF) | ((rry & 0xFFF) << 32))
            tc.set_args(env, img)
            self.assertOracleMatch("00101270", tc)

    def test_mpeg_extensions_and_raw8(self):
        """00105DC0 (_quantMatrixExtension), 00105E70 (_pictureDisplayExtension),
        00105F60 (_copyrightExtension), 00106628 (_cpr8), 00106E60 (_doCSC2),
        00107490, 001074D8, 00107520, 00107588, 00107870 (_getpic)."""
        # 00105DC0 (_quantMatrixExtension): all flags 0 vs all flags 1
        for flag in (0, 1):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x001054A8, flag)
            _stub_ret(tc, 0x00104F48, 0)
            _stub_ret(tc, 0x00104F18, 0)
            _stub_ret(tc, 0x00107F20, 0)
            self.assertOracleMatch("00105DC0", tc)

        # 00105E70 (_pictureDisplayExtension): all 6 count combinations (1, 2, 3)
        for d748, d7ac, d7b0, d7c0 in (
            (1, 0, 1, 1), (1, 0, 0, 1), (1, 0, 0, 0),
            (0, 3, 0, 1), (0, 3, 0, 0), (0, 1, 0, 0),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x001054A8, 0x1234)
            tc.write_u32(0x001DB748, d748)
            tc.write_u32(0x001DB7AC, d7ac)
            tc.write_u32(0x001DB7B0, d7b0)
            tc.write_u32(0x001DB7C0, d7c0)
            self.assertOracleMatch("00105E70", tc)

        # 00105F60 (_copyrightExtension)
        tc_cp = TestCase.synthetic(load_vu0=False)
        _stub_ret(tc_cp, 0x001054A8, 0x5A)
        self.assertOracleMatch("00105F60", tc_cp)

        # 00106628 (_cpr8): D_001DB7AC == 3 vs != 3, flagE0 == 0 vs != 0
        # Use param[4] == 0 (qwc == 0) so D8_QWC == 0 exits the hardware-DMA poll immediately,
        # plus count == 0 for non-zero param[4] to cover the stride arithmetic branches!
        for d7ac, flag_e0, count, width in (
            (3, 0, 2, 0),
            (3, 32, 0, 4),
            (1, 0, 1, 0),
            (1, 32, 2, 0),
            (1, 32, 0, 4),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_io(0x1000D400, 0)
            tc.set_io(0x1000D000, 0)
            tc.set_io(0x1000D020, 0)
            ctx = tc.alloc(0x80, align=16)
            inner = tc.alloc(0x100, align=16)
            tc.write_u32(ctx + 0x40, inner)
            tc.write_u32(inner + 0xD8, 0x00500000)
            tc.write_u32(inner + 0xE0, flag_e0)
            tc.write_u32(inner + 0xE4, 4)
            tc.write_u32(0x001DB5E4, ctx)
            tc.write_u32(0x001DB7AC, d7ac)
            param = tc.alloc(32, align=16)
            tc.write_u32(param + 0, 0x00600000)
            tc.write_u32(param + 12, count)
            tc.write_u32(param + 16, width)
            tc.set_args(param)
            self.assertOracleMatch("00106628", tc)

        # 00106E60 (_doCSC2): stub 00107698 to set D_001DB5C8 = 2 (breaks wait loop),
        # test both D_001DB5C0 == 0 and != 0 (via stub setting D_001DB5C0 = 1)
        for err_flag in (0, 1):
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_io(0x10002010, 0)  # IPU_CTRL bit 31 clear
            _stub_ret(tc, 0x001090B0, 5)
            _stub_ret(tc, 0x00109F60, 0)
            _stub_ret(tc, 0x00107F20, 0)
            _stub_ret(tc, 0x00109EF8, 0)
            _stub_ret(tc, 0x001090D0, 0)
            # 00107698 sets D_001DB5C8 = 2 and D_001DB5C0 = err_flag
            tc.write_u32(0x00107698 + 0, 0x3C08001E)
            tc.write_u32(0x00107698 + 4, 0x24090002)
            tc.write_u32(0x00107698 + 8, 0xAD09B5C8)
            tc.write_u32(0x00107698 + 12, 0x240A0000 | err_flag)
            tc.write_u32(0x00107698 + 16, 0xAD0AB5C0)
            tc.write_u32(0x00107698 + 20, 0x03E00008)
            tc.write_u32(0x00107698 + 24, 0x0000102D)
            tc.set_args(0x00400000, 0x410)
            self.assertOracleMatch("00106E60", tc)

        # 00107490, 001074D8, 00107520, 00107588
        for addr, args in (
            ("00107490", (0x00500000, 32)),
            ("001074D8", (0x00500000, 32)),
            ("00107520", (0x00500000, 20, 15)),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x00107870, 1)
            mpeg = tc.alloc(0x80, align=16)
            work = tc.alloc(0x100, align=16)
            tc.write_u32(mpeg + 0x40, work)
            tc.set_args(mpeg, *args)
            self.assertOracleMatch(addr, tc)

        tc_dm = TestCase.synthetic(load_vu0=False)
        mpeg = tc_dm.alloc(0x80, align=16)
        state = tc_dm.alloc(0x100, align=16)
        tc_dm.write_u32(mpeg + 0x40, state)
        tc_dm.write_u32(state + 0x94, 1)
        tc_dm.write_u32(state + 0x98, 2)
        tc_dm.write_u32(state + 0x9C, 3)
        o0, o1, o2 = tc_dm.alloc(4), tc_dm.alloc(4), tc_dm.alloc(4)
        tc_dm.set_args(mpeg, o0, o1, o2)
        self.assertOracleMatch("00107588", tc_dm)

        # 00107870 (_getpic): error flag early exit + events 0, 1, 2, 3, 4/5
        tc_err = TestCase.synthetic(load_vu0=False)
        _stub_ret(tc_err, 0x00107EF0, 0)
        mpeg = tc_err.alloc(0x80, align=16)
        work = tc_err.alloc(0x100, align=16)
        tc_err.write_u32(mpeg + 0x40, work)
        tc_err.write_u32(work + 0x36 * 4, 1)
        tc_err.set_args(mpeg)
        self.assertOracleMatch("00107870", tc_err)

        for ev in (0, 1, 2, 3, 4):
            tc = TestCase.synthetic(load_vu0=False)
            mpeg = tc.alloc(0x80, align=16)
            work = tc.alloc(0x100, align=16)
            tc.write_u32(mpeg + 0x40, work)
            tc.write_u32(work + 0x35 * 4, 0)   # == D_001DB7AC (0) -> breaks inner while (D_001DB7AC != s0[0x35])
            tc.write_u32(0x001DB7AC, 0)
            _stub_ret(tc, 0x001056E8, ev)
            # Set D_001DBE80 = 1 inside handlers (or 001056E8 for ev==4) to terminate loop after 1 iter
            if ev == 4:
                _stub_write_u32_and_ret(tc, 0x001056E8, 0x001DBE80, 1, 4)
            else:
                _stub_write_u32_and_ret(tc, 0x00107CB8, 0x001DBE80, 1, 0)
                _stub_write_u32_and_ret(tc, 0x00107B08, 0x001DBE80, 1, 0)
            tc.set_args(mpeg)
            self.assertOracleMatch("00107870", tc)

    # ------------------------------------------------------------------
    # 2. POSIX stubs & putnum (001098C0..00109B48)
    # ------------------------------------------------------------------
    def test_posix_stubs_and_putnum(self):
        """001098C0 (write), 00109940 (read), 001099B8..00109B20, 00109B48 (putnum)."""
        # 001098C0 (write): bad fd, init fail, init ok + write, already init
        for fd, init_g, init_ret in ((0, 0, 1), (1, 0, 0), (1, 0, 1), (2, 1, 1)):
            tc = TestCase.synthetic(load_vu0=False)
            tc.write_u32(0x001DBF60, init_g)
            _stub_ret(tc, 0x0010AB00, init_ret)
            _stub_ret(tc, 0x0010A8E0, 5)
            buf = tc.alloc_bytes(b"hello")
            tc.set_args(fd, buf, 5)
            self.assertOracleMatch("001098C0", tc)

        # 00109940 (read): bad fd, init fail, init ok + read, already init
        for fd, init_g, init_ret in ((1, 0, 1), (0, 0, 0), (0, 0, 1), (0, 1, 1)):
            tc = TestCase.synthetic(load_vu0=False)
            tc.write_u32(0x001DBF60, init_g)
            _stub_ret(tc, 0x0010AB00, init_ret)
            _stub_ret(tc, 0x0010AA30, 3)
            buf = tc.alloc(16, align=8)
            tc.set_args(fd, buf, 16)
            self.assertOracleMatch("00109940", tc)

        # EIO errno setters: 001099B8, 00109AF8, 00109B20
        for addr in ("001099B8", "00109AF8", "00109B20"):
            tc = TestCase.synthetic(load_vu0=False)
            err_slot = tc.alloc(8, align=4)
            _stub_ret_u32(tc, 0x00117AB8, err_slot)
            self.assertOracleMatch(addr, tc)

        # Constant stubs: 001099E0 (-1), 001099F0 (-1), 00109AA8 (1)
        for addr in ("001099E0", "001099F0", "00109AA8"):
            tc = TestCase.synthetic(load_vu0=False)
            self.assertOracleMatch(addr, tc)

        # 00109AD0 (kill): pid != 1 (returns 0) and pid == 1 (calls _Exit)
        for pid in (0, 1):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x00108FC0, 0)
            tc.set_args(pid, 9)
            self.assertOracleMatch("00109AD0", tc)

        # 00109B48 (putnum): hex digits 0..9 and a..f
        tc_pn = TestCase.synthetic(load_vu0=False)
        _stub_ret(tc_pn, 0x00109730, 0)
        tc_pn.set_args(0x0123CAFE)
        self.assertOracleMatch("00109B48", tc_pn)

    # ------------------------------------------------------------------
    # 3. Kernel sync barriers, InitThread, iRotateThreadReadyQueue, topThread
    # ------------------------------------------------------------------
    def test_kernel_barriers_and_threads(self):
        """0010A0A0..0010A140, 0010A160 (topThread), 0010A238 (InitThread), 0010A3A8."""
        for addr, callee, arg in (
            ("0010A0A0", 0x00109140, 2),
            ("0010A0C0", 0x00109150, 2),
            ("0010A0E0", 0x00109160, 3),
            ("0010A100", 0x00109170, 3),
            ("0010A120", 0x00109180, 0x12345678),
            ("0010A140", 0x00109190, 0),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, callee, 1)
            tc.set_args(arg)
            self.assertOracleMatch(addr, tc)

        # 0010A238 (InitThread): already init, CreateSema fail, CreateThread fail, full success
        for cur_tid, sema_r, th_r in ((5, 1, 2), (0, -1, 2), (0, 10, -1), (0, 10, 7)):
            tc = TestCase.synthetic(load_vu0=False)
            tc.write_u32(0x001DBF68, cur_tid)
            _stub_ret(tc, 0x001093A0, sema_r)
            _stub_ret(tc, 0x001091A0, th_r)
            _stub_ret(tc, 0x001093B0, 0)
            _stub_ret(tc, 0x001091C0, 0)
            _stub_ret(tc, 0x00109290, 1)
            _stub_ret(tc, 0x00109230, 0)
            self.assertOracleMatch("0010A238", tc)

        # 0010A3A8 (iRotateThreadReadyQueue): prio>=0x80, uninit flag==0, success
        for prio, flag in ((0x80, 1), (5, 0), (5, 1)):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x001093D0, 0)
            tc.write_u32(0x001DBF68, flag)
            tc.write_u32(0x001F6B90, 11)
            tc.write_u32(0x001F6B9C, 2)
            tc.set_args(prio)
            self.assertOracleMatch("0010A3A8", tc)

        # 0010A160 (topThread): infinite while(1) dispatch loop — verify all 4 commands
        # (0=Wakeup, 1=Rotate, 2=Suspend, 99=default kprintf) by halting on 5th WaitSema call
        # and verifying identical memory mutations (queue index & call trace log)!
        tc = TestCase.synthetic(load_vu0=False)
        log_buf = tc.alloc(64, align=16)
        log_idx = tc.alloc(8, align=4)
        tc.write_u32(log_idx, 0)

        def _stub_log_call(fn_addr: int, tag: int) -> None:
            hi_i, lo_i = (log_idx >> 16) & 0xFFFF, log_idx & 0xFFFF
            hi_b, lo_b = (log_buf >> 16) & 0xFFFF, log_buf & 0xFFFF
            code = [
                0x3C080000 | hi_i, 0x35080000 | lo_i, 0x8D090000,
                0x3C0A0000 | hi_b, 0x354A0000 | lo_b, 0x01495021,
                0x240B0000 | (tag & 0xFFFF),
                0xAD4B0000,         # sw tag, 0($t2)
                0xAD440004,         # sw $a0, 4($t2)
                0x25290008,         # addiu $t1, $t1, 8
                0xAD090000,
                0x03E00008, 0x0000102D,
            ]
            for i, w in enumerate(code):
                tc.write_u32(fn_addr + i * 4, w)

        _stub_log_call(0x001092D0, 0x10)
        _stub_log_call(0x00109250, 0x20)
        _stub_log_call(0x00109310, 0x30)
        _stub_log_call(0x0010B568, 0x40)

        # WaitSema (001093E0): returns 0 for calls 0..3, jumps to RET_MAGIC on call 4
        cnt = tc.alloc(8, align=4)
        tc.write_u32(cnt, 0)
        hi_c, lo_c = (cnt >> 16) & 0xFFFF, cnt & 0xFFFF
        hi_m, lo_m = (dt.RET_MAGIC >> 16) & 0xFFFF, dt.RET_MAGIC & 0xFFFF
        wait_stub = [
            0x3C080000 | hi_c, 0x35080000 | lo_c, 0x8D090000,
            0x252A0001, 0xAD0A0000,
            0x292B0004,         # slti $t3, $t1, 4
            0x15600004,         # bnez $t3, +4 (return 0)
            0x00000000,
            0x3C190000 | hi_m, 0x37390000 | lo_m, 0x03200008, 0x00000000,
            0x03E00008, 0x0000102D,
        ]
        for i, w in enumerate(wait_stub):
            tc.write_u32(0x001093E0 + i * 4, w)

        queue = tc.alloc(0x500, align=16)
        tc.write_u32(queue + 0, 0)  # index = 0
        # 4 entries: cmd=0 arg=7, cmd=1 arg=8, cmd=2 arg=9, cmd=99 arg=0
        tc.write_bytes(queue + 8, bytes([0, 7, 1, 8, 2, 9, 99, 0]))
        tc.set_args(queue)
        # Since topThread never returns, frame unwind isn't executed; compare RAM mutations & log directly!
        res = run_oracle("0010A160", tc, check_canaries=True)
        # Verify identical queue index progression (0 -> 4) and identical 4-command dispatch log
        self.assertEqual(res.read_u32(queue, "orig"), 4)
        self.assertEqual(res.read_u32(queue, "c"), 4)
        self.assertEqual(res.read_bytes(log_buf, 32, "orig"), res.read_bytes(log_buf, 32, "c"))
        self.assertGreaterEqual(len(res.orig_pcs), 45)

    # ------------------------------------------------------------------
    # 4. DECI2 wrappers, TTY handler/read/putchar, itof, printfloat
    # ------------------------------------------------------------------
    def test_deci2_and_tty_functions(self):
        """0010A508..0010A678, 0010A6C8, 0010A748, 0010AA30, 0010ABC0, 0010ABF8, 0010ACA8."""
        # All 9 DECI2 wrappers call 001097D0(cmd, &stack_args)
        for addr, args in (
            ("0010A508", (5,)),
            ("0010A530", (5, 0x2A)),
            ("0010A560", (5,)),
            ("0010A588", (5, 0x01C04000, 0x123)),
            ("0010A5C0", (5, 0x01C04000, 0x45)),
            ("0010A5F8", (5, 3)),
            ("0010A628", (5,)),
            ("0010A650", (5,)),
            ("0010A678", (0x01C04000,)),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x001097D0, 0)
            tc.set_args(*args)
            self.assertOracleMatch(addr, tc)

        # 0010A6C8 (QueuePeekWriteDone): normal advance AND wrap-around at buffer end
        for wrap in (False, True):
            tc = TestCase.synthetic(load_vu0=False)
            q = tc.alloc(0x40, align=16)
            tc.write_u32(q + 0, 16)  # size = 16
            tc.write_u32(q + 4, 2)   # count
            tc.write_u32(q + 8, q + 16)
            tc.write_u32(q + 12, (q + 16 + 15) if wrap else (q + 16 + 2))
            tc.set_args(q)
            self.assertOracleMatch("0010A6C8", tc)

        # 0010A748 (sceTtyHandler): code=0 (noop), code=3 (write ok & fail),
        # code=1 len=0 (drain pkt), code=1 len>0 (recv ok & fail & overflow),
        # code=4 (write_len==0 & !=0), code=5 (noop)
        for code_v, len_v, recv_r, send_r, wlen, rlen in (
            (0, 0, 0, 0, 0, 0),
            (3, 0, 0, 10, 20, 0),
            (3, 0, 0, -1, 20, 0),
            (1, 0, 0, 0, 0, 16),
            (1, 16, 16, 0, 0, 0),
            (1, 0x145, -1, 0, 0, 0),
            (4, 0, 0, 0, 0, 0),
            (4, 0, 0, 0, 8, 0),
            (5, 0, 0, 0, 0, 0),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x0010A588, recv_r)
            _stub_ret(tc, 0x0010A5C0, send_r)
            _stub_ret(tc, 0x0010B568, 0)
            tty = tc.alloc(0x40, align=16)
            wbuf = tc.alloc(0x40, align=16)
            rbuf = tc.alloc(0x200, align=16)
            tc.write_u16(rbuf, 16)  # pkt len = 16 -> 4 payload bytes (12..15)
            tc.write_bytes(rbuf + 12, b"ABCD")
            dev = tc.alloc(0x60, align=16)
            tc.write_u32(dev + 0, 32)
            tc.write_u32(dev + 4, 0)
            tc.write_u32(dev + 8, dev + 16)
            tc.write_u32(dev + 12, dev + 16)
            tc.write_u32(tty + 0x00, 7)
            tc.write_u32(tty + 0x04, wlen)
            tc.write_u32(tty + 0x08, rlen)
            tc.write_u32(tty + 0x0C, 1)
            tc.write_u32(tty + 0x10, wbuf)
            tc.write_u32(tty + 0x14, rbuf)
            tc.write_u32(tty + 0x18, dev)
            tc.set_args(code_v, len_v, tty)
            self.assertOracleMatch("0010A748", tc)

        # 0010AA30 (sceTtyRead): max_len==0, newline stop, cr stop, max_len reached
        for data, max_len in ((b"abc\n", 10), (b"xy\r", 10), (b"hello", 3), (b"x", 0)):
            tc = TestCase.synthetic(load_vu0=False)
            dev = tc.alloc(0x40, align=16)
            tc.write_u32(dev + 0, 32)
            tc.write_u32(dev + 4, len(data))
            tc.write_u32(dev + 8, dev + 16)
            tc.write_u32(dev + 12, dev + 16 + len(data))
            tc.write_bytes(dev + 16, data)
            tc.write_u32(0x001F7128, dev)
            out_buf = tc.alloc(32, align=8)
            tc.set_args(out_buf, max_len)
            self.assertOracleMatch("0010AA30", tc)

        # 0010ABC0 (kputchar) & 0010ACA8 (serialPutchar)
        for ch in (ord("A"), ord("\n")):
            tc1 = TestCase.synthetic(load_vu0=False)
            tc1.set_io(0x1000F130, 0)
            tc1.set_args(ch)
            self.assertOracleMatch("0010ABC0", tc1)

            tc2 = TestCase.synthetic(load_vu0=False)
            tc2.set_io(0x1000F130, 0)
            tc2.set_args(ch)
            self.assertOracleMatch("0010ACA8", tc2)

        # 0010ABF8 (deci2Putchar): normal char, newline flush, full buffer (>=0x7E) flush
        for count, ch in ((0, ord("X")), (5, ord("\n")), (0x7E, ord("Z"))):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x0010A678, 0)
            tc.write_u32(0x001DBF6C, count)
            tc.set_args(ch)
            self.assertOracleMatch("0010ABF8", tc)

    def test_itof_and_printfloat_0010AD70_0010AE38(self):
        """0010AD70 (itof) & 0010AE38 (printfloat): zero, positive, negative, tiny, large."""
        for v in (0, 1, -1, 42, -999999, 0x0040000000000001):
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_args64(v & 0xFFFFFFFFFFFFFFFF)
            self.assertOracleMatch("0010AD70", tc)

        for d in (0.5, -3.25, 1234.5, 0.00045):
            tc = TestCase.synthetic(load_vu0=False)
            put_fn = tc.alloc(16, align=16)
            _stub_ret(tc, put_fn, 0)
            tc.write_u32(0x001DBF70, put_fn)
            _stub_ret(tc, 0x0010B568, 0)
            tc.set_args64(f64_bits(d))
            self.assertOracleMatch("0010AE38", tc)


if __name__ == "__main__":
    unittest.main()
