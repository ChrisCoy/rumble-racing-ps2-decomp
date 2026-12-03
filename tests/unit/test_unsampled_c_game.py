"""Bit-exact synthetic unit tests for ALL 49 remaining game pure-C functions
(00120AC0..001D0100), including all 23 bad-recorded-sample game functions and
0019A3A0 (tested with stubbed 001C6A90 so there is no uninit callee spill).

Functions tested (49 total):
  - Engine boot/mem/pad/IO (11): 00120AC0, 00120B10, 00120BB0, 00121490, 001215B0,
                                 00121620, 001224D0, 00122860, 00122960, 001272E0,
                                 00153580
  - Scene/loop/frontend (14):    0015CA20, 00163F80, 00164170, 00165780, 00165B50,
                                 001670A0, 00167580, 00167730, 00167860, 0017E200,
                                 0017E330, 0017E750, 001815D0, 00182FF0
  - Splash/screens/path (6):     00183750, 0019A3A0, 001A5B00, 001A9FC0, 001ABF00,
                                 001AC670
  - Audio/MPEG/video/DMA (18):   001ACA80, 001B6100, 001B7BA0, 001B8840, 001B88E0,
                                 001B9090, 001B9420, 001BCF10, 001BD210, 001C15D0,
                                 001C15E0, 001C19F0, 001C1A00, 001C2F70, 001CFEB0,
                                 001CFFF0, 001D0090, 001D0100
"""
from __future__ import annotations

import unittest

from tests.oracle import GP_BASE, OracleTestCase, TestCase


def _stub_ret(tc: TestCase, addr: int, val: int = 0) -> None:
    tc.write_u32(addr, 0x03E00008)
    tc.write_u32(addr + 4, 0x24020000 | (val & 0xFFFF))


def _stub_ret_u32(tc: TestCase, addr: int, val: int) -> None:
    tc.write_u32(addr, 0x3C020000 | ((val >> 16) & 0xFFFF))
    tc.write_u32(addr + 4, 0x03E00008)
    tc.write_u32(addr + 8, 0x34420000 | (val & 0xFFFF))


def _stub_ret_f32(tc: TestCase, addr: int, bits: int = 0x3F800000) -> None:
    # lui $t0, hi; ori $t0, $t0, lo; jr $ra; mtc1 $t0, $f0
    tc.write_u32(addr + 0, 0x3C080000 | ((bits >> 16) & 0xFFFF))
    tc.write_u32(addr + 4, 0x35080000 | (bits & 0xFFFF))
    tc.write_u32(addr + 8, 0x03E00008)
    tc.write_u32(addr + 12, 0x44880000)


def _stub_seq_ret(tc: TestCase, addr: int, counter_addr: int, values: list[int]) -> None:
    """Install a 2-instruction trampoline (`j body; nop`) at `addr` to avoid overflowing small functions."""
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
    body = tc.alloc(len(code) * 4, align=16)
    for i, w in enumerate(code):
        tc.write_u32(body + i * 4, w)
    tc.write_u32(addr + 0, 0x08000000 | ((body >> 2) & 0x03FFFFFF))
    tc.write_u32(addr + 4, 0x00000000)


def _stub_write_u8_and_ret(tc: TestCase, addr: int, target_addr: int, write_val: int, ret_val: int = 0) -> None:
    hi = ((target_addr + 0x8000) >> 16) & 0xFFFF
    lo = target_addr & 0xFFFF
    tc.write_u32(addr + 0, 0x3C080000 | hi)
    tc.write_u32(addr + 4, 0x24090000 | (write_val & 0xFF))
    tc.write_u32(addr + 8, 0xA1090000 | lo)
    tc.write_u32(addr + 12, 0x03E00008)
    tc.write_u32(addr + 16, 0x24020000 | (ret_val & 0xFFFF))


class TestUnsampledCGameFunctions(OracleTestCase):

    # ------------------------------------------------------------------
    # 1. Engine boot, memory arena, pad/CDVD/CFUN, 2D quad (11 functions)
    # ------------------------------------------------------------------
    def test_engine_boot_mem_pad_cfun_quad(self):
        """00120AC0, 00120B10, 00120BB0, 00121490, 001215B0, 00121620,
        001224D0, 00122860, 00122960, 001272E0, 00153580."""
        # 00120AC0
        for p1, p2 in ((0, 0), (0x01C10000, 0x01C20000)):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x001202D0, 0)
            tc.write_u32(GP_BASE - 0x2764, p1)
            tc.write_u32(GP_BASE - 0x2750, p2)
            self.assertOracleMatch("00120AC0", tc)

        # 00120B10: first alloc returns ptr, second returns 0 (1 probe step), third returns ptr
        tc_b10 = TestCase.synthetic(load_vu0=False)
        cnt = tc_b10.alloc(8, align=4)
        _stub_seq_ret(tc_b10, 0x001201F0, cnt, [0x01C10000, 0, 0x01C20000])
        self.assertOracleMatch("00120B10", tc_b10)

        # 00120BB0
        tc_bb0 = TestCase.synthetic(load_vu0=False)
        _stub_ret(tc_bb0, 0x001209B0, 0)
        hdr = tc_bb0.alloc(32, align=16)
        tc_bb0.write_u32(GP_BASE - 0x2768, 0x100)
        tc_bb0.write_u32(GP_BASE - 0x2764, 0x01C20000)
        tc_bb0.write_u32(GP_BASE - 0x2750, hdr)
        self.assertOracleMatch("00120BB0", tc_bb0)

        # 00121490, 001215B0, 00121620
        tc_1490 = TestCase.synthetic(load_vu0=False)
        buf14 = tc_1490.alloc(0x200, align=16)
        _stub_ret_u32(tc_1490, 0x001201F0, buf14)
        for fn in (0x001C86F0, 0x00163F80, 0x00120B10, 0x001A7770, 0x001224D0,
                   0x001AB4A0, 0x00122860, 0x001C2F70, 0x00122690):
            _stub_ret(tc_1490, fn, 0)
        self.assertOracleMatch("00121490", tc_1490)

        tc_15b0 = TestCase.synthetic(load_vu0=False)
        for fn in (0x001202D0, 0x00122750, 0x001C3010, 0x00122960, 0x001AB5C0,
                   0x001A78C0, 0x00120AC0, 0x00164170):
            _stub_ret(tc_15b0, fn, 0)
        self.assertOracleMatch("001215B0", tc_15b0)

        tc_1620 = TestCase.synthetic(load_vu0=False)
        for fn in (0x00121490, 0x00168090, 0x001215B0):
            _stub_ret(tc_1620, fn, 0)
        tc_1620.set_args(1, 0x001F5C04)
        self.assertOracleMatch("00121620", tc_1620)

        # 001224D0: cdInit fail (0 -> -1) & full success (1 -> 0)
        for cd_ok in (0, 1):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x001112D0, cd_ok)
            for fn in (0x00111C10, 0x0010CEF8, 0x0010FAE0, 0x00109290, 0x00109230,
                       0x0010F928, 0x001115B8, 0x00111868):
                _stub_ret(tc, fn, 1)
            _stub_ret_u32(tc, 0x001201F0, tc.alloc(0x200, align=16))
            self.assertOracleMatch("001224D0", tc)

        # 00122860 & 00122960
        for init_r, open_seq in ((0, [1, 1]), (1, [0, 1]), (1, [1, 0]), (1, [1, 1])):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x0010E640, init_r)
            _stub_ret(tc, 0x00122960, 0)
            cnt = tc.alloc(8, align=4)
            _stub_seq_ret(tc, 0x0010E8A0, cnt, open_seq)
            tc.set_args(1)
            self.assertOracleMatch("00122860", tc)

        for active_f, e0, e1 in ((0, 0, 0), (1, 1, 0), (1, 0, 1)):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x0010EA88, 0)
            _stub_ret(tc, 0x0010E820, 0)
            tc.write_u8(GP_BASE - 0x2364, active_f)
            tc.write_u8(GP_BASE - 0x2360, e0)
            tc.write_u8(GP_BASE - 0x2360 + 0x2C, e1)
            self.assertOracleMatch("00122960", tc)

        # 001272E0 (RR_HandleCfun): positive & negative item->count
        tc_cf = TestCase.synthetic(load_vu0=False)
        _stub_ret(tc_cf, 0x00127B10, 0)
        _stub_ret(tc_cf, 0x00127E70, 37)
        cfun = tc_cf.alloc(0x80, align=8)
        tc_cf.write_u32(cfun + 4, 0x0C + 2 * 0x14)  # 2 items
        tc_cf.write_s32(cfun + 0x0C + 4, 3)         # pos count
        tc_cf.write_s32(cfun + 0x0C + 12, 0x10)
        tc_cf.write_s32(cfun + 0x0C + 16, 0x20)
        tc_cf.write_s32(cfun + 0x20 + 4, -2)        # neg count
        tc_cf.write_s32(cfun + 0x20 + 12, 0x30)
        tc_cf.write_s32(cfun + 0x20 + 16, 0x40)
        _stub_ret_u32(tc_cf, 0x00127DB0, cfun)
        _stub_ret_u32(tc_cf, 0x00127D30, 0x00500000)
        ctx = tc_cf.alloc(0x40, align=8)
        tc_cf.set_args(ctx)
        self.assertOracleMatch("001272E0", tc_cf)

        # 00153580 (2D textured quad): pending==0 and pending!=0
        for pending in (0, 8):
            tc = TestCase.synthetic(load_vu0=False)
            for fn in (0x0012DF70, 0x0012C340, 0x001561E0, 0x001562A0, 0x00156210):
                _stub_ret(tc, fn, 0)
            st = tc.alloc(0x700, align=16)
            tc.write_u32(st + 0x570, 0x00600000)
            tc.write_u32(st + 0x574, 0x00600040)
            tc.write_u32(st + 0x608, pending)
            tc.write_u32(0x001E9BA0, st)
            tc.set_args(0x80, 0x80, 0x80, 10, 20, 100, 40)
            self.assertOracleMatch("00153580", tc)

    # ------------------------------------------------------------------
    # 2. Scene / loops / car interaction / frontend init (14 functions)
    # ------------------------------------------------------------------
    def test_scene_loops_and_collision_helpers(self):
        """0015CA20, 00163F80, 00164170, 00165780, 00165B50, 001670A0, 00167580,
        00167730, 00167860, 0017E200, 0017E330, 0017E750, 001815D0, 00182FF0."""
        # 0015CA20
        tc_ca = TestCase.synthetic(load_vu0=False)
        _stub_ret(tc_ca, 0x00157B00, 0)
        tc_ca.write_u32(GP_BASE + 0x4E0, 2)
        tc_ca.write_u32(GP_BASE + 0x4F0 + 8, 0x12345678)
        tc_ca.set_args(0)
        self.assertOracleMatch("0015CA20", tc_ca)

        # 00163F80: stub sin/atan/alloc/post-init so 5x16384 table loops finish in ~1.2M insns
        tc_3f80 = TestCase.synthetic(load_vu0=False)
        tbl_buf = tc_3f80.alloc(0x10000, align=16)
        _stub_ret_u32(tc_3f80, 0x001201F0, tbl_buf)
        _stub_ret_f32(tc_3f80, 0x00115FB8, 0x3F000000)
        _stub_ret_f32(tc_3f80, 0x00115968, 0x3E800000)
        _stub_ret(tc_3f80, 0x00163F00, 0)
        self.assertOracleMatch("00163F80", tc_3f80, max_insns=2_500_000)

        # 00164170
        tc_4170 = TestCase.synthetic(load_vu0=False)
        _stub_ret(tc_4170, 0x001202D0, 0)
        self.assertOracleMatch("00164170", tc_4170)

        # 00165780: mode=1 and mode=0 across state values (5, 6, 11, 14, 0)
        callees_5780 = [
            0x00120C30, 0x00123370, 0x001259C0, 0x00125D70, 0x00126A30, 0x001272D0,
            0x00127540, 0x00127C40, 0x00128030, 0x0012A9E0, 0x0012B280, 0x0012C120,
            0x0012D550, 0x0012DD60, 0x00135A90, 0x001461B0, 0x00153290, 0x0015D560,
            0x00160130, 0x00163DC0, 0x001641C0, 0x00164400, 0x00168220, 0x00169700,
            0x0016B070, 0x0016BCD0, 0x0016C9E0, 0x0016D670, 0x0016FC80, 0x0016FD20,
            0x00183190, 0x001A8390, 0x001ABF60, 0x001AC480, 0x001AC670, 0x001ADD10,
            0x001B5EF0, 0x001B6BD0, 0x001B8520, 0x001BD1B0, 0x001BE430, 0x001BF1D0,
            0x001C0790, 0x001CA060, 0x001CB100, 0x001CC020, 0x001CD0D0, 0x001CEEA0,
            0x001CF0B0, 0x001CFEA0, 0x001D3D10,
        ]
        for mode, st_val in ((1, 0), (0, 11), (0, 5), (0, 14), (0, 6), (0, 0)):
            tc = TestCase.synthetic(load_vu0=False)
            for fn in callees_5780:
                _stub_ret(tc, fn, 0)
            cfg = tc.alloc(0x80, align=8)
            tc.write_u32(GP_BASE + 0xAD0, cfg)
            tc.write_u8(GP_BASE + 0xAF4, st_val)
            tc.set_args(mode)
            self.assertOracleMatch("00165780", tc)

        # 00165B50: 1 iteration of wait loop + 1 iteration of audio wait loop
        tc_5b50 = TestCase.synthetic(load_vu0=False)
        for fn in (0x00122810, 0x00123090, 0x00123DC0, 0x00124A00, 0x0012C160,
                   0x0012C370, 0x0012C460, 0x0012DF20, 0x0012F4C0, 0x00134C10,
                   0x00164C20, 0x0016FD40, 0x00183200, 0x001ABF60, 0x001CC120,
                   0x001CC950, 0x001CCE90):
            _stub_ret(tc_5b50, fn, 1)
        c1, c2 = tc_5b50.alloc(8, align=4), tc_5b50.alloc(8, align=4)
        _stub_seq_ret(tc_5b50, 0x001B67F0, c1, [0, 1])
        _stub_seq_ret(tc_5b50, 0x00123510, c2, [0, 1])
        cfg = tc_5b50.alloc(0x80, align=8)
        tc_5b50.write_u32(GP_BASE + 0xAD0, cfg)
        tc_5b50.write_u8(GP_BASE + 0xAF4, 4)
        self.assertOracleMatch("00165B50", tc_5b50)

        # 001670A0: 1-player & 2-player race setup + 1 frame of active race loop
        callees_70a0 = [
            0x00122810, 0x00124A00, 0x0012C1B0, 0x0012C1F0, 0x0012C210, 0x0012C460,
            0x001361E0, 0x00149890, 0x001549B0, 0x00154A10, 0x00154A30, 0x00154A80,
            0x001555F0, 0x0015C400, 0x0015CCB0, 0x0015DBA0, 0x0015FC10, 0x00160170,
            0x00162670, 0x00163BE0, 0x00163E10, 0x00163E60, 0x00164A40, 0x00164CD0,
            0x00164D80, 0x00166110, 0x00166480, 0x00166CB0, 0x00166D00,
            0x0016B0F0, 0x0016B110, 0x0016B790, 0x0016B900, 0x0017B500, 0x001ACC00,
            0x001BE2A0, 0x001CA070, 0x001CB160, 0x001CC0E0, 0x001CC2E0, 0x001CC950,
            0x001D3C40, 0x001D3F10,
        ]
        for two_p, d880, cfg2c, d722, d888 in (
            (0, 0, 0, 0, 0),
            (0, 1, 0, 1, 1),
            (1, 0, 1, 0, 1),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            for fn in callees_70a0:
                _stub_ret(tc, fn, 1)
            # 00165C80 flips GP8(0xAF4) to 0 so the while loop exits after 1 iteration!
            _stub_write_u8_and_ret(tc, 0x00165C80, GP_BASE + 0xAF4, 0, 0)
            g_6648 = tc.alloc(0x2400, align=16)
            tc.write_u32(g_6648 + 0x2340, 1)
            tc.write_u32(GP_BASE - 0x6648, g_6648)
            g_3d00 = tc.alloc(0x40, align=8)
            tc.write_u32(GP_BASE - 0x3D00, g_3d00)
            cfg = tc.alloc(0x80, align=8)
            tc.write_u32(cfg + 0x2C, cfg2c)
            tc.write_u32(GP_BASE + 0xAD0, cfg)
            tc.write_u32(GP_BASE + 0xAE0, 2)
            tc.write_u8(GP_BASE + 0xACF, two_p)
            tc.write_u8(GP_BASE + 0xAF4, 4)
            tc.write_u8(0x00228880, d880)
            tc.write_u8(0x00228722, d722)
            tc.write_u8(0x00228888, d888)
            self.assertOracleMatch("001670A0", tc)

        # 00167580: 1 frame of stage-4 loop with dma_pending=1 & HW_DMAC_STAT bit 0x100 set
        tc_7580 = TestCase.synthetic(load_vu0=False)
        for fn in (0x00122810, 0x00163E60, 0x0012C1B0, 0x0012C210, 0x00164CD0,
                   0x001A0040, 0x001647C0, 0x00164D80, 0x00183B50, 0x0012C460, 0x00122760):
            _stub_ret(tc_7580, fn, 1)
        _stub_write_u8_and_ret(tc_7580, 0x001AB5F0, 0x001F21E4, 0, 0)
        rctx = tc_7580.alloc(0x40, align=16)
        tc_7580.write_u8(rctx + 0x1D, 1)
        tc_7580.write_u32(0x001ED950, rctx)
        tc_7580.write_u8(0x001F21E4, 4)
        tc_7580.set_io(0x1000E010, 0x100)
        self.assertOracleMatch("00167580", tc_7580)

        # 00167730 & 00167860
        for loaded in (0, 0x01C20000):
            tc = TestCase.synthetic(load_vu0=False)
            for fn in (0x0016AFE0, 0x001B6990, 0x00182FF0, 0x001676C0, 0x0011ACD4,
                       0x001A83A0, 0x00120E60, 0x001C4C80):
                _stub_ret(tc, fn, 0x100)
            _stub_ret_u32(tc, 0x001223A0, loaded)
            node = tc.alloc(0xA00, align=16)
            tc.write_u32(0x001F28FC, node)
            self.assertOracleMatch("00167730", tc)

        tc_7860 = TestCase.synthetic(load_vu0=False)
        for fn in (0x00121230, 0x001A0090, 0x001B6BD0, 0x0016B070, 0x00183190):
            _stub_ret(tc_7860, fn, 0)
        self.assertOracleMatch("00167860", tc_7860)

        # 0017E200: obj==NULL, spawned==NULL, spawned!=NULL (flags 0 & 0x40)
        for has_obj, has_sp, obj_fl in ((False, False, 0), (True, False, 0), (True, True, 0x40)):
            tc = TestCase.synthetic(load_vu0=False)
            obj = tc.alloc(0x40, align=16) if has_obj else 0
            if obj:
                tc.write_u32(obj + 0, obj_fl)
                tc.write_u8(obj + 4, 3)
                tc.write_f32(obj + 8, 1.0)
                tc.write_f32(obj + 12, 2.0)
                tc.write_f32(obj + 16, 3.0)
                tc.write_f32(obj + 0x18, 4.0)
            sp = tc.alloc(0x80, align=16) if has_sp else 0
            if sp:
                sub = tc.alloc(0x160, align=16)
                tc.write_u32(sp + 0x0C, sub)
            _stub_ret_u32(tc, 0x0014AFA0, obj)
            _stub_ret_u32(tc, 0x0014A630, sp)
            p1 = tc.alloc(0x200, align=16)
            tc.write_f32(p1 + 0x1B4, 5.0)
            tc.set_args(p1)
            self.assertOracleMatch("0017E200", tc)

        # 0017E330: draft transfer (same sec, diff2<diff1, next sec, clamp, early return, fallback 0016D0A0)
        for a8, o1_flags, o2_d4, sec1, sec2, d1, d2 in (
            (0, 0x40000000, 0x80000000, 5, 5, 20.0, 10.0),  # spawn + swap + draft + clamp + early return
            (1, 0x00000040, 0x80000000, 5, 6, 10.0, 20.0),  # adjacent sec + flag 0x40 -> calls 0016D0A0
            (1, 0x00000000, 0x80000000, 6, 5, 20.0, 10.0),  # no swap, sec2->sec1 adjacent
            (1, 0x00000004, 0x00000000, 1, 2, 1.0, 1.0),    # flag 4 set -> direct 0016D0A0
        ):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x0017E200, 0)
            _stub_ret(tc, 0x0016D0A0, 0)
            o1 = tc.alloc(0x200, align=16)
            o2 = tc.alloc(0x200, align=16)
            tc.write_u32(o1 + 0xA8, a8)
            tc.write_u32(o1 + 0x154, o1_flags)
            tc.write_f32(o1 + 0xD8, 50.0)
            tc.write_f32(o1 + 0x118, d1)
            tc.write_f32(o1 + 0x13C, 20.0)
            tc.write_s16(o1 + 0x15C, sec1)
            tc.write_s16(o1 + 0x160, sec2)
            tc.write_u32(o2 + 0xD4, o2_d4)
            tc.write_f32(o2 + 0xD8, 30.0)
            tc.write_f32(o2 + 0x118, d2)
            tc.write_f32(o2 + 0x13C, 20.0)
            tc.write_s16(o2 + 0x15C, sec2)
            tc.write_s16(o2 + 0x160, sec1)
            tc.set_args(1, o1, o2, 2)
            self.assertOracleMatch("0017E330", tc)

        # 0017E750
        for st_bits, rng_v in ((0x40000000, 0), (0x00000004, 5), (0x00000004, 15), (0x80000000, 0)):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x00127E70, rng_v)
            obj = tc.alloc(0x200, align=16)
            tc.write_u32(obj + 0x154, st_bits)
            tc.write_u16(obj + 0xC4, 99)
            tc.set_args(obj)
            self.assertOracleMatch("0017E750", tc)

        # 001815D0
        for arg1_null, st, f10c, f2c, cc, f0, f4 in (
            (True, 0, 0, 0, 0, 0, 0),
            (False, 1, 0, 0, 1, 1, -3),
            (False, 7, 1, 1, 0, 0, 2),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            for fn in (0x001D4400, 0x001AC1C0, 0x001ADAF0):
                _stub_ret(tc, fn, 0)
            cfg = tc.alloc(0x40, align=8)
            tc.write_u32(cfg + 0x2C, f2c)
            tc.write_u32(0x001F21C0, cfg)
            a0 = tc.alloc(0x120, align=16)
            tc.write_s16(a0 + 0xCC, cc)
            tc.write_s16(a0 + 0xCE, 5)
            tc.write_u32(a0 + 0xD4, 0x01000000)
            tc.write_u16(a0 + 0xF0, f0)
            tc.write_u8(a0 + 0xF4, f4 & 0xFF)
            a1 = 0
            if not arg1_null:
                a1 = tc.alloc(0x180, align=16)
                sub = tc.alloc(0x40, align=16)
                tc.write_u8(a1 + 0xC6, st)
                tc.write_u32(a1 + 0x10C, f10c)
                tc.write_u32(a1 + 0x158, sub)
            tc.set_args(a0, a1)
            self.assertOracleMatch("001815D0", tc)

        # 00182FF0
        tc_2ff0 = TestCase.synthetic(load_vu0=False)
        fe_buf = tc_2ff0.alloc(0x1100, align=16)
        sub_buf = tc_2ff0.alloc(0x400, align=16)
        cnt = tc_2ff0.alloc(8, align=4)
        _stub_seq_ret(tc_2ff0, 0x00120E60, cnt, [fe_buf, sub_buf])
        for fn in (0x001209B0, 0x001C4BF0, 0x0019FAB0, 0x001C2F70):
            _stub_ret(tc_2ff0, fn, 1)
        cfg = tc_2ff0.alloc(0x80, align=8)
        tc_2ff0.write_u32(GP_BASE + 0xAD0, cfg)
        self.assertOracleMatch("00182FF0", tc_2ff0)

    # ------------------------------------------------------------------
    # 3. Splash screen, record screen (0019A3A0), UI scale, path gen (6 functions)
    # ------------------------------------------------------------------
    def test_splash_records_scale_and_pathgen(self):
        """00183750, 0019A3A0, 001A5B00, 001A9FC0, 001ABF00, 001AC670."""
        # 00183750: 310-frame splash loop with stubbed callees (~25k insns total)
        for res_v in (0, 0x01C20000):
            tc = TestCase.synthetic(load_vu0=False)
            for fn in (0x0011ACD4, 0x00121230, 0x00122760, 0x0012C340, 0x0012C370,
                       0x0012DF70, 0x0016FD80, 0x0019FD00, 0x001A0040, 0x001A0090,
                       0x001A0180, 0x001A83A0, 0x001B84D0, 0x001B8520, 0x001B9420,
                       0x001CC5E0, 0x001CC950):
                _stub_ret(tc, fn, 1)
            _stub_ret_u32(tc, 0x001223A0, res_v)
            gpA = tc.alloc(0x700, align=16)
            tc.write_u32(gpA + 0x608, 4)
            tc.write_u32(GP_BASE - 0x7B50, gpA)
            tc.write_u32(GP_BASE - 0x6640, tc.alloc(0x100, align=16))
            self.assertOracleMatch("00183750", tc)

        # 0019A3A0: stub 001C6A90 & UI renderers (avoids the documented callee 00168DEC
        # uninit $s1 spill while thoroughly testing BOTH 1P & 2P leaderboard insertion,
        # countdown timers, input exit, and cleanup!).
        callees_9a3a0 = [
            0x001A0090, 0x001A64B0, 0x001A6960, 0x001C5E30, 0x001A0180,
            0x001A27A0, 0x001C67F0, 0x001C76E0, 0x001A4C50, 0x001A4D30,
            0x001A75A0, 0x001A32F0, 0x001A4DD0, 0x001A1CF0, 0x001A2C50,
            0x001A4A30, 0x001A2130, 0x001C74D0, 0x001703C0, 0x001C6A90,
            0x00188ED0, 0x00189090, 0x00185960, 0x00189190, 0x0012C3F0,
        ]
        for b6, a36, a38, b7, btn_r in (
            (1, 0, 0, 0, 0),    # init with 0 entries -> sets screen 200
            (1, 1, 0, 1, 1),    # 1P record insert + button press + exit
            (1, 1, 1, 1, 0),    # 2P record insert + timer decay
        ):
            tc = TestCase.synthetic(load_vu0=False)
            for fn in callees_9a3a0:
                _stub_ret(tc, fn, 1)
            _stub_ret(tc, 0x00189090, btn_r)
            _stub_ret(tc, 0x00185960, 0x100)
            base = tc.alloc(0xC00, align=16)
            tc.write_u8(base + 6, b6)
            tc.write_u8(base + 7, b7)
            tc.write_u8(base + 0xA36, a36)
            tc.write_u8(base + 0xA38, a38)
            tc.write_bytes(base + 0xA39, b"ACE\0")
            tc.write_bytes(base + 0xA44, b"PRO\0")
            tc.write_u32(base + 0xA50, 1000)
            tc.write_u8(base + 0xA54, 1)
            tc.write_u32(base + 0x8F0, 500)
            tc.write_s16(base + 0x968, 2)
            tc.write_u32(GP_BASE + 0x120C, base)
            tc.write_u32(GP_BASE + 0xBC4, 5)
            tc.write_u16(GP_BASE + 0x1304, 0)
            tc.write_u8(0x002288B2, 0)
            self.assertOracleMatch("0019A3A0", tc)

        # 001A5B00: NULL header & valid header scaling
        for has_hdr in (False, True):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x0019FC60, 0)
            fe = tc.alloc(0x500, align=16)
            tc.write_u32(GP_BASE + 0x120C, fe)
            if has_hdr:
                hdr = tc.alloc(0x40, align=8)
                tc.write_u32(fe + 0x40C + 4, hdr)
                sobj = tc.alloc(0x40, align=8)
                tc.write_f32(sobj + 0x1C, 2.0)
                tc.write_f32(sobj + 0x20, 3.0)
                _stub_ret_u32(tc, 0x001A83A0, sobj)
            tc.set_args(1, 0, 100, 50, 200, 100)
            self.assertOracleMatch("001A5B00", tc)

        # 001A9FC0 (path generator): different random seeds & node counts
        for rng_vals, count in (
            ([0x00100000, 0x00600000, 0x007FFFFF, 0x00000001], 12),
            ([0x00000000], 4),
            ([0x007FFFFF], 6),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            cnt = tc.alloc(8, align=4)
            _stub_seq_ret(tc, 0x00127ED0, cnt, rng_vals)
            nodes = tc.alloc(count * 16 + 32, align=16)
            ctx = tc.alloc(0x80, align=16)
            tc.write_u32(ctx + 0x60, nodes)
            tc.write_u32(ctx + 0x64, count)
            tc.set_fargs(0.5)
            tc.set_args(ctx)
            self.assertOracleMatch("001A9FC0", tc)

        # 001ABF00 & 001AC670
        tc_abf = TestCase.synthetic(load_vu0=False)
        for fn in (0x001255E0, 0x001AC6B0, 0x00125D30, 0x001263D0, 0x001ACA80,
                   0x00126690, 0x001ABFB0, 0x001ACC00):
            _stub_ret(tc_abf, fn, 0)
        tc_abf.set_args(3)
        self.assertOracleMatch("001ABF00", tc_abf)

        tc_ac6 = TestCase.synthetic(load_vu0=False)
        for fn in (0x001ABF60, 0x001B67D0, 0x001ACBA0, 0x001AD840, 0x001ACC00):
            _stub_ret(tc_ac6, fn, 0)
        self.assertOracleMatch("001AC670", tc_ac6)

    # ------------------------------------------------------------------
    # 4. Audio / MPEG / video player / SPR DMA batcher / MC / init (18 functions)
    # ------------------------------------------------------------------
    def test_audio_video_dma_mc_and_init(self):
        """001ACA80, 001B6100, 001B7BA0, 001B8840, 001B88E0, 001B9090, 001B9420,
        001BCF10, 001BD210, 001C15D0, 001C15E0, 001C19F0, 001C1A00, 001C2F70,
        001CFEB0, 001CFFF0, 001D0090, 001D0100."""
        # 001ACA80
        for flag in (0, 1):
            tc = TestCase.synthetic(load_vu0=False)
            for fn in (0x001ABFB0, 0x001AB860, 0x001ABA00, 0x001266A0):
                _stub_ret(tc, fn, 0)
            tc.write_u32(0x001F31BC, flag)
            self.assertOracleMatch("001ACA80", tc)

        # 001B6100: alloc==0 & status==1 (error), alloc misaligned & status!=1 (success)
        for alloc_v, poll_seq in ((0, [0, 1]), (0x01C20010, [0, 2, 2, 0x55]), (0x01C20040, [2, 2, 0x66])):
            tc = TestCase.synthetic(load_vu0=False)
            for fn in (0x001B6770, 0x001A7930, 0x001A79B0, 0x001B6240):
                _stub_ret(tc, fn, 0)
            _stub_ret_u32(tc, 0x001201F0, alloc_v)
            cnt = tc.alloc(8, align=4)
            _stub_seq_ret(tc, 0x0010B630, cnt, poll_seq)
            tc.set_args(0x1000, 0x01C10000)
            self.assertOracleMatch("001B6100", tc)

        # 001B7BA0: 2 loop iterations (<64 -> 64)
        tc_7ba = TestCase.synthetic(load_vu0=False)
        _stub_ret(tc_7ba, 0x001AB720, 0)
        cnt = tc_7ba.alloc(8, align=4)
        _stub_seq_ret(tc_7ba, 0x001B7B70, cnt, [10, 64])
        tc_7ba.set_args(0)
        self.assertOracleMatch("001B7BA0", tc_7ba)

        # 001B8840
        tc_884 = TestCase.synthetic(load_vu0=False)
        for fn in (0x001B7C10, 0x001075C8, 0x00163E60, 0x001B7BA0):
            _stub_ret(tc_884, fn, 0x100)
        tc_884.set_args(0)
        self.assertOracleMatch("001B8840", tc_884)

        # 001B88E0: 8 slots covering NULL, inactive, elapsed<interval, flag72!=0, 001075A8!=0, decode ok
        tc_88e = TestCase.synthetic(load_vu0=False)
        _stub_ret_u32(tc_88e, 0x00163E60, 100_000_000)
        for fn in (0x00107490, 0x001AB5F0, 0x001B7DE0, 0x001A7EB0, 0x001A7F60, 0x001B8790):
            _stub_ret(tc_88e, fn, 1)
        c75 = tc_88e.alloc(8, align=4)
        _stub_seq_ret(tc_88e, 0x001075A8, c75, [1, 0])
        ptr_tbl = tc_88e.alloc(32, align=16)
        tc_88e.write_u32(0x001ED11C, ptr_tbl)
        # Note: 001B88E0 indexes *(base + 0x1DD870), so base = slot_offset (0, 0x100, 0x200...)
        # Wait: ptr_tbl[0]=0 (NULL), ptr_tbl[1]=0x100 (offset into 0x1DD800.. -> valid RAM!)
        for idx, (off, active, flag72, interval) in enumerate((
            (0, 0, 0, 0.0),         # NULL
            (0x00000010, 0, 0, 0.0),  # inactive
            (0x00000100, 1, 0, 99.0), # elapsed < interval
            (0x00000200, 1, 1, 0.0),  # flag72 != 0 -> B8790
            (0x00000300, 1, 0, 0.0),  # 001075A8 != 0 -> B8790
            (0x00000400, 1, 0, 0.0),  # full decode path + B7DE0
        )):
            tc_88e.write_u32(ptr_tbl + idx * 4, off)
            if off:
                tc_88e.write_u8(off + 0x1DD870, active)
                tc_88e.write_u8(off + 0x1DD872, flag72)
                tc_88e.write_u64(off + 0x1DD898, 0)
                tc_88e.write_f32(off + 0x1DD8A0, interval)
                tc_88e.write_u32(off + 0x1DD818, 0)
                tc_88e.write_u32(off + 0x1DD874, 0xFFFFFFFF)
        self.assertOracleMatch("001B88E0", tc_88e)

        # 001B9090: 1 decoded video frame (first=1 + pending flush + frame timing) then callback exit!
        tc_909 = TestCase.synthetic(load_vu0=False)
        for fn in (0x001B8AE0, 0x001B8B80, 0x001B8840, 0x001B7B70, 0x001B88E0,
                   0x0012DF20, 0x0012C160, 0x0016FD40, 0x0012DF70, 0x0012C340,
                   0x0016FD80, 0x00122810, 0x0012C370, 0x0012C460, 0x001B8790,
                   0x001B7FE0, 0x001B8EA0, 0x001B8B40):
            _stub_ret(tc_909, fn, 0)
        # Timer advances by 20M ticks (>0.0303s) on second call
        ct = tc_909.alloc(8, align=4)
        _stub_seq_ret(tc_909, 0x00163E60, ct, [0, 20_000_000, 40_000_000])
        # Callback returns 0 on iter 1 (renders frame 0), returns 1 on iter 2 (exits loop)
        cb_fn = tc_909.alloc(64, align=16)
        ccb = tc_909.alloc(8, align=4)
        _stub_seq_ret(tc_909, cb_fn, ccb, [0, 1])
        gpA = tc_909.alloc(0x700, align=16)
        tc_909.write_u32(gpA + 0x608, 4)
        tc_909.write_u32(GP_BASE - 0x7B50, gpA)
        tc_909.write_u8(0x001DD871, 0)
        tc_909.write_u32(0x001DD8A4, 0)
        tc_909.write_u32(0x001DD888, 320)
        tc_909.write_u32(0x001DD88C, 240)
        tc_909.set_args(0, cb_fn, 0)
        self.assertOracleMatch("001B9090", tc_909)

        # 001B9420: handle == -1 and handle != -1
        for h in (-1, 5):
            tc = TestCase.synthetic(load_vu0=False)
            for fn in (0x001B7FE0, 0x001ABF60, 0x00126680, 0x001B8530,
                       0x001B86E0, 0x001B9090, 0x001B8650, 0x00125E30):
                _stub_ret(tc, fn, 1)
            _stub_ret(tc, 0x00125F30, h)
            tc.set_args(0x01C10000, 0, 0, 2)
            self.assertOracleMatch("001B9420", tc)

        # 001BCF10 & 001BD210
        tc_cf1 = TestCase.synthetic(load_vu0=False)
        for fn in (0x00100FB0, 0x00109620, 0x00101270, 0x00100AB0):
            _stub_ret(tc_cf1, fn, 0)
        d_ed = tc_cf1.alloc(0x1C00, align=16)
        tc_cf1.write_u32(0x001ED120, d_ed)
        tc_cf1.set_args(0)
        self.assertOracleMatch("001BCF10", tc_cf1)

        for en in (0, 1):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x001BCF10, 0)
            d_ed = tc.alloc(0x1C00, align=16)
            tc.write_u8(d_ed + 0x1B80, en)
            tc.write_u32(d_ed + 0x194C, 2)
            tc.write_u32(0x001ED120, d_ed)
            self.assertOracleMatch("001BD210", tc)

        # Empty stubs: 001C15D0, 001C19F0, 001C1A00
        for addr in ("001C15D0", "001C19F0", "001C1A00"):
            self.assertOracleMatch(addr, TestCase.synthetic(load_vu0=False))

        # 001C15E0 (SPR DMA batcher): count==0, direct pack, force_flush w/ DMA (mem_addr==0 & !=0)
        for rem, flag1c, c14, mem_addr, pend in (
            (0, 0, 0, 0, 0),
            (2, 0, 0, 0, 0),
            (2, 1, 10, 0, 1),
            (2, 1, 10, 0x00500000, 0),
            (2, 1, 0, 0, 0),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret_u32(tc, 0x0012C750, 0x00600000)
            _stub_ret(tc, 0x0012C770, 0)
            _stub_ret(tc, 0x00109620, 0)
            tc.set_io(0x1000E010, 0x100)
            tc.set_io(0x1000E000, 0)
            ctx = tc.alloc(0x40, align=16)
            tc.write_u32(ctx + 0x00, 0)
            tc.write_u32(ctx + 0x04, 0x70000000)
            tc.write_u32(ctx + 0x08, 0x70000040)
            tc.write_u32(ctx + 0x14, c14)
            tc.write_u32(ctx + 0x18, c14)
            tc.write_u8(ctx + 0x1C, flag1c)
            tc.write_u8(ctx + 0x1D, pend)
            tc.write_u32(ctx + 0x20, mem_addr)
            tc.write_u32(ctx + 0x24, 0x100)
            tc.write_u32(0x001ED950, ctx)
            src = tc.alloc(0x200, align=16)
            param = tc.alloc(16, align=8)
            tc.write_u32(param + 0, rem)
            tc.write_u32(param + 4, src)
            tc.set_args(param)
            self.assertOracleMatch("001C15E0", tc)

        # 001C2F70: mcInit fail & success
        for st in (-1, 0):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x001C3010, 0)
            _stub_ret(tc, 0x00112630, st)
            _stub_ret(tc, 0x001C4C80, 0)
            self.assertOracleMatch("001C2F70", tc)

        # 001CFEB0, 001CFFF0, 001D0090, 001D0100
        tc_feb = TestCase.synthetic(load_vu0=False)
        for fn in (0x00120BB0, 0x001641B0, 0x00122840, 0x0012A950, 0x0012B190,
                   0x001B9BC0, 0x0012BF20, 0x0012D750, 0x0016FC80, 0x001A8350):
            _stub_ret(tc_feb, fn, 1)
        self.assertOracleMatch("001CFEB0", tc_feb)

        tc_fff = TestCase.synthetic(load_vu0=False)
        for fn in (0x001CFEB0, 0x0012B140, 0x0012B370):
            _stub_ret(tc_fff, fn, 0)
        self.assertOracleMatch("001CFFF0", tc_fff)

        tc_090 = TestCase.synthetic(load_vu0=False)
        for fn in (0x00123090, 0x001D0050, 0x00122760, 0x0012B700, 0x0012C370):
            _stub_ret(tc_090, fn, 0)
        cb = tc_090.alloc(64, align=16)
        cnt = tc_090.alloc(8, align=4)
        _stub_seq_ret(tc_090, cb, cnt, [1, 0])
        tc_090.set_args(cb, 0x42)
        self.assertOracleMatch("001D0090", tc_090)

        tc_100 = TestCase.synthetic(load_vu0=False)
        for fn in (0x001CFFF0, 0x001D0090, 0x001CC950, 0x001D0020):
            _stub_ret(tc_100, fn, 0)
        cb1, cb2 = tc_100.alloc(16, align=16), tc_100.alloc(16, align=16)
        _stub_ret(tc_100, cb1, 0)
        _stub_ret(tc_100, cb2, 0)
        tc_100.set_args(cb1, cb2, 0x11, 0x22)
        self.assertOracleMatch("001D0100", tc_100)


if __name__ == "__main__":
    unittest.main()
