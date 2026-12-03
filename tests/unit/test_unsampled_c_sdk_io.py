"""Bit-exact synthetic unit tests for ALL 67 remaining SDK I/O pure-C functions
(0010C040..00112840): SIF RPC, FileIO, SifLoadFile, libpad, libcdvd, and libmc.

Functions tested (67 total):
  - SIF RPC (6):       0010C040, 0010C198, 0010C2F0, 0010C340, 0010C530, 0010CC48
  - FileIO (12):       0010CCF8, 0010CD30, 0010CD38, 0010CD48, 0010CE90, 0010CF30,
                       0010D0F0, 0010D1E8, 0010D338, 0010D3D0, 0010D578, 0010D760
  - SifLoadFile (8):   0010DB08, 0010DB40, 0010DF50, 0010E058, 0010E078, 0010E0A0,
                       0010E190, 0010E3A0
  - libpad (14):       0010E640, 0010E820, 0010EA88, 0010EBA0, 0010EBF0, 0010ECE8,
                       0010EF30, 0010F488, 0010F598, 0010F5F0, 0010F648, 0010F718,
                       0010F780, 0010F850
  - libcdvd (24):      0010FA18, 0010FD58, 0010FE80, 001109A0, 00110AE0, 00110D70,
                       00110E40, 00110EF0, 001117B0, 00111A50, 00111B28, 00111CD0,
                       00111D90, 00111E88, 00112088, 00112170, 001121A0, 001121D8,
                       00112208, 00112270, 001123E0, 00112430, 00112488, 001124D0
  - libmc (3):         00112630, 001127B0, 00112840
"""
from __future__ import annotations

import unittest

from tools import difftest as dt
from tests.oracle import OracleTestCase, TestCase, run_oracle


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


class TestUnsampledCSdkIO(OracleTestCase):

    # ------------------------------------------------------------------
    # 1. SIF RPC (6 functions)
    # ------------------------------------------------------------------
    def test_sif_rpc_helpers(self):
        """0010C040, 0010C198, 0010C2F0, 0010C340, 0010C530, 0010CC48."""
        # 0010C040 (_sceRpcGetFPacket2): in-range index & out-of-range fallback
        for idx in (1, -1, 5):
            tc = TestCase.synthetic(load_vu0=False)
            ring = tc.alloc(0x40, align=8)
            pkts = tc.alloc(0x100, align=16)
            tc.write_u32(ring + 0x1C, pkts)
            tc.write_u32(ring + 0x20, 4)
            _stub_ret_u32(tc, 0x0010C010, pkts + 0xC0)
            tc.set_args(ring, idx)
            self.assertOracleMatch("0010C040", tc)

        # 0010C198 (sceSifGetOtherData): pkt==NULL, sync ok/sema_fail/cmd_fail, async ok/fail
        for has_pkt, mode, sema_r, cmd_r in (
            (False, 0, 1, 1),
            (True, 0, -1, 1),
            (True, 0, 5, 0),
            (True, 0, 5, 1),
            (True, 1, 0, 1),
            (True, 1, 0, 0),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            pkt = tc.alloc(0x40, align=16) if has_pkt else 0
            if pkt:
                tc.write_u32(pkt + 0x18, 77)
            _stub_ret_u32(tc, 0x0010BF48, pkt)
            _stub_ret(tc, 0x0010BFF0, 0)
            _stub_ret(tc, 0x001093A0, sema_r)
            _stub_ret(tc, 0x001093B0, 0)
            _stub_ret(tc, 0x001093E0, 0)
            _stub_ret(tc, 0x0010BB10, cmd_r)
            req = tc.alloc(0x20, align=8)
            tc.set_args(req, 0x00300000, 0x00400000, 0x40, mode)
            self.assertOracleMatch("0010C198", tc)

        # 0010C2F0 (_search_svdata): empty, nested hit, miss
        for target_key in (42, 99):
            tc = TestCase.synthetic(load_vu0=False)
            sv2 = tc.alloc(0x40, align=8)
            tc.write_u32(sv2 + 0, 42)
            sv1 = tc.alloc(0x40, align=8)
            tc.write_u32(sv1 + 0, 10)
            tc.write_u32(sv1 + 0x38, sv2)
            n2 = tc.alloc(0x20, align=8)
            tc.write_u32(n2 + 0x08, sv1)
            n1 = tc.alloc(0x20, align=8)
            tc.write_u32(n1 + 0x08, 0)
            tc.write_u32(n1 + 0x14, n2)
            cont = tc.alloc(0x40, align=8)
            tc.write_u32(cont + 0x28, n1)
            tc.set_args(target_key, cont)
            self.assertOracleMatch("0010C2F0", tc)

        # 0010C340 (_request_bind): server found & server NULL
        for found in (True, False):
            tc = TestCase.synthetic(load_vu0=False)
            pkt = tc.alloc(0x40, align=16)
            srv = tc.alloc(0x20, align=8) if found else 0
            if srv:
                tc.write_u32(srv + 0x08, 0x111)
                tc.write_u32(srv + 0x14, 0x222)
            _stub_ret_u32(tc, 0x0010C010, pkt)
            _stub_ret_u32(tc, 0x0010C2F0, srv)
            _stub_ret(tc, 0x0010BB50, 1)
            cli = tc.alloc(0x40, align=8)
            tc.write_u32(cli + 0x14, 0xAA)
            tc.write_u32(cli + 0x1C, 0xBB)
            tc.write_u32(cli + 0x20, 0xCC)
            tc.set_args(cli, tc.alloc(0x40))
            self.assertOracleMatch("0010C340", tc)

        # 0010C530 (_request_call): empty queue + wakeup vs non-empty queue + no wakeup
        for has_head, sema_id, active in ((False, 5, 0), (True, -1, 1)):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x0010A310, 0)
            cont = tc.alloc(0x40, align=8)
            tail = tc.alloc(0x50, align=8)
            item = tc.alloc(0x50, align=8)
            tc.write_u32(cont + 0, sema_id & 0xFFFFFFFF)
            tc.write_u32(cont + 4, active)
            tc.write_u32(cont + 12, tail if has_head else 0)
            tc.write_u32(cont + 16, tail if has_head else 0)
            tc.write_u32(item + 0x40, cont)
            req = tc.alloc(0x50, align=8)
            tc.write_u32(req + 0x34, item)
            for off in (0x10, 0x14, 0x1C, 0x20, 0x24, 0x28, 0x2C, 0x30):
                tc.write_u32(req + off, 0x100 + off)
            tc.set_args(req)
            self.assertOracleMatch("0010C530", tc)

        # 0010CC48 (sceSifRpcLoop): infinite loop — run 1 request + 1 sleep then halt
        tc = TestCase.synthetic(load_vu0=False)
        log = tc.alloc(16, align=8)
        tc.write_u32(log, 0)
        # 0010CA18 returns [req_ptr, 0] on calls 0 and 1
        req_ptr = tc.alloc(0x40, align=8)
        cnt = tc.alloc(8, align=4)
        _stub_seq_ret(tc, 0x0010CA18, cnt, [req_ptr, 0])
        # 0010CA68 records $a0 into log[0] and returns
        hi_l, lo_l = (log >> 16) & 0xFFFF, log & 0xFFFF
        tc.write_u32(0x0010CA68 + 0, 0x3C080000 | hi_l)
        tc.write_u32(0x0010CA68 + 4, 0x35080000 | lo_l)
        tc.write_u32(0x0010CA68 + 8, 0xAD040000)
        tc.write_u32(0x0010CA68 + 12, 0x03E00008)
        tc.write_u32(0x0010CA68 + 16, 0x0000102D)
        # 001092C0 (SleepThread) marks log[4]=1 and jumps to RET_MAGIC
        hi_m, lo_m = (dt.RET_MAGIC >> 16) & 0xFFFF, dt.RET_MAGIC & 0xFFFF
        tc.write_u32(0x001092C0 + 0, 0x3C080000 | hi_l)
        tc.write_u32(0x001092C0 + 4, 0x35080000 | lo_l)
        tc.write_u32(0x001092C0 + 8, 0x24090001)
        tc.write_u32(0x001092C0 + 12, 0xAD090004)
        tc.write_u32(0x001092C0 + 16, 0x3C190000 | hi_m)
        tc.write_u32(0x001092C0 + 20, 0x37390000 | lo_m)
        tc.write_u32(0x001092C0 + 24, 0x03200008)
        tc.write_u32(0x001092C0 + 28, 0x00000000)
        tc.set_args(tc.alloc(0x20))
        res = run_oracle("0010CC48", tc)
        self.assertEqual(res.read_u32(log, "orig"), req_ptr)
        self.assertEqual(res.read_u32(log, "c"), req_ptr)
        self.assertEqual(res.read_u32(log + 4, "orig"), 1)
        self.assertEqual(res.read_u32(log + 4, "c"), 1)

    # ------------------------------------------------------------------
    # 2. FileIO (12 functions: 0010CCF8..0010D760)
    # ------------------------------------------------------------------
    def test_fileio_functions(self):
        """0010CCF8, 0010CD30, 0010CD38, 0010CD48, 0010CE90, 0010CF30,
        0010D0F0, 0010D1E8, 0010D338, 0010D3D0, 0010D578, 0010D760."""
        # 0010CCF8 (get_iob), 0010CD30, 0010CD38
        for fd in (0, 5, 16, 0xFFFFFFFF):
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_args(fd)
            self.assertOracleMatch("0010CCF8", tc)
        self.assertOracleMatch("0010CD30", TestCase.synthetic(load_vu0=False))
        self.assertOracleMatch("0010CD38", TestCase.synthetic(load_vu0=False))

        # 0010CD48 (sceFsInit): bind fail, rpc fail, full success
        for bind_r, rpc_r in ((-1, 0), (0, -1), (0, 0)):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x0010BD60, 0)
            _stub_ret(tc, 0x0010C3F0, bind_r)
            _stub_ret(tc, 0x0010BCB0, 0)
            _stub_ret(tc, 0x0010C5C0, rpc_r)
            tc.write_u32(0x001F9D10 + 0x24, 1)
            tc.write_u32(0x001F9B40, 0x12345678)
            self.assertOracleMatch("0010CD48", tc)

        # 0010CE90: both memcmp paths
        for seq in ([0, 0], [1, -1], [1, 1]):
            tc = TestCase.synthetic(load_vu0=False)
            cnt = tc.alloc(8, align=4)
            _stub_seq_ret(tc, 0x0011954C, cnt, seq)
            self.assertOracleMatch("0010CE90", tc)

        # 0010CF30 (sceOpen): init==0, version err, lock busy, no slot, rpc fail, neg fd, success
        for init_g, ce90, cd30, has_slot, rpc_r, fd_res, fname in (
            (0, 1, 0, True, 0, 3, b"host:a"),
            (1, 0, 1, True, 0, 3, b"host:a"),
            (1, 0, 0, False, 0, 3, b"host:a"),
            (1, 0, 0, True, -1, 3, b"host:a"),
            (1, 0, 0, True, 0, -2, b""),
            (1, 0, 0, True, 0, 7, b"cdrom0:\\TEST.BIN;1"),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            tc.write_u32(0x001DBF7C, init_g)
            _stub_ret(tc, 0x0010CD48, 0)
            _stub_ret(tc, 0x0010CE90, ce90)
            _stub_ret(tc, 0x0010CD30, cd30)
            _stub_ret(tc, 0x0010CD38, 0)
            _stub_ret_u32(tc, 0x0010CC88, (0x001F9C10 + 0x20) if has_slot else 0)
            _stub_ret(tc, 0x0010C5C0, rpc_r)
            tc.write_u32(0x001F9B40, fd_res & 0xFFFFFFFF)
            fn_ptr = tc.alloc_cstr(fname)
            tc.set_args(fn_ptr, 1, 0x1A4)
            self.assertOracleMatch("0010CF30", tc)

        # 0010D0F0 (sceClose), 0010D1E8 (sceLseek), 0010D3D0 (sceRead), 0010D578 (sceWrite)
        for init_g, cd30, flags, rpc_r, misalign in (
            (0, 0, 1, 0, 0),
            (1, 1, 1, 0, 0),
            (1, 0, 0, 0, 0),
            (1, 0, 1, -1, 0),
            (1, 0, 1, 0, 0),
            (1, 0, 0x20008001, 0, 5),  # async + uncached + misaligned write
        ):
            for addr in ("0010D0F0", "0010D1E8", "0010D3D0", "0010D578"):
                tc = TestCase.synthetic(load_vu0=False)
                tc.write_u32(0x001DBF7C, init_g)
                tc.write_u32(0x001F9C10 + 0, 9)      # iop fd
                tc.write_u32(0x001F9C10 + 4, flags)  # flags
                tc.write_u32(0x001F9B40, 64)
                _stub_ret(tc, 0x0010CD30, cd30)
                _stub_ret(tc, 0x0010CD38, 0)
                _stub_ret(tc, 0x0010BCB0, 0)
                _stub_ret(tc, 0x0010C5C0, rpc_r)
                buf = tc.alloc(64, align=16) + misalign
                if addr == "0010D0F0":
                    tc.set_args(0)
                elif addr == "0010D1E8":
                    tc.set_args(0, 128, 1)
                else:
                    tc.set_args(0, buf, 20)
                self.assertOracleMatch(addr, tc)

        # 0010D338 (fs_read_intr): len0/len1 combinations
        for len0, len1 in ((0, 0), (4, 0), (0, 5), (6, 4)):
            tc = TestCase.synthetic(load_vu0=False)
            fb = tc.alloc(0x100, align=16)
            d0 = tc.alloc(32, align=8)
            d1 = tc.alloc(32, align=8)
            tc.write_u32(fb + 0, len0)
            tc.write_u32(fb + 4, len1)
            tc.write_u32(fb + 8, d0)
            tc.write_u32(fb + 12, d1)
            tc.write_bytes(fb + 0x10, b"12345678")
            tc.write_bytes(fb + 0x50, b"ABCDEFGH")
            arg_ptr = tc.alloc(8, align=4)
            tc.write_u32(arg_ptr, fb)
            tc.set_args(arg_ptr)
            self.assertOracleMatch("0010D338", tc)

        # 0010D760 (sceIoctl): cmd==1 (poll ok/busy/bad fd) & cmd!=1 (aligned/unaligned/async/fail)
        for init_g, cd30, flags, cmd, poll_r, rpc_r, align_off in (
            (0, 0, 0, 1, 0, 0, 0),
            (1, 0, 1, 1, 1, 0, 0),
            (1, 0, 1, 1, 0, 0, 0),
            (1, 1, 1, 2, 0, 0, 0),
            (1, 0, 0, 2, 0, 0, 0),
            (1, 0, 1, 2, 0, -1, 0),
            (1, 0, 1, 2, 0, 0, 0),
            (1, 0, 0x8001, 2, 0, 0, 4),  # unaligned + async
        ):
            tc = TestCase.synthetic(load_vu0=False)
            tc.write_u32(0x001DBF7C, init_g)
            tc.write_u32(0x001F9C10 + 0, 3)
            tc.write_u32(0x001F9C10 + 4, flags)
            tc.write_u32(0x001F9B40, 0)
            _stub_ret(tc, 0x0010CD48, 0)
            _stub_ret(tc, 0x0010CD30, cd30)
            _stub_ret(tc, 0x0010CD38, 0)
            _stub_ret(tc, 0x0010C7B0, poll_r)
            _stub_ret(tc, 0x0010C5C0, rpc_r)
            arg = tc.alloc(0x440, align=16) + align_off
            tc.set_args(0, cmd, arg)
            self.assertOracleMatch("0010D760", tc)

    # ------------------------------------------------------------------
    # 3. SifLoadFile & IOP helpers (8 functions: 0010DB08..0010E3A0)
    # ------------------------------------------------------------------
    def test_sif_loadfile_functions(self):
        """0010DB08, 0010DB40, 0010DF50, 0010E058, 0010E078, 0010E0A0, 0010E190, 0010E3A0."""
        # 0010DB08 (sceSifLoadFileReset)
        self.assertOracleMatch("0010DB08", TestCase.synthetic(load_vu0=False))

        # 0010DB40 (sceSifLoadModuleBuffer): init fail, ver fail, args==NULL, short args, >0xFC args, rpc fail
        for r1, r2, has_args, alen, rpc_r in (
            (-1, 0, False, 0, 0),
            (0, 1, False, 0, 0),
            (0, 0, False, 0, 0),
            (0, 0, True, 8, 0),
            (0, 0, True, 0x120, -1),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x0010D9A0, r1)
            _stub_ret(tc, 0x0010DAA0, r2)
            _stub_ret(tc, 0x0010C5C0, rpc_r)
            abuf = tc.alloc(0x140, align=8) if has_args else 0
            tc.set_args(0x00500000, alen, abuf)
            self.assertOracleMatch("0010DB40", tc)

        # 0010DF50 (_sceSifLoadElfPart), 0010E058, 0010E078
        for r1, r2, rpc_r, out_status in ((-1, 0, 0, 1), (0, 1, 0, 1), (0, 0, -1, 1), (0, 0, 0, 0), (0, 0, 0, 0x00100008)):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x0010D9A0, r1)
            _stub_ret(tc, 0x0010DAA0, r2)
            _stub_ret(tc, 0x0010C5C0, rpc_r)
            tc.write_u32(0x001F9D80, out_status)
            tc.write_u32(0x001F9D84, 0x001F16F0)
            p = tc.alloc_cstr(b"cdrom0:\\ELF")
            a = tc.alloc_cstr(b"arg")
            res = tc.alloc(16, align=4)
            tc.set_args(p, a, res, 1)
            self.assertOracleMatch("0010DF50", tc)

        for addr, args_n in (("0010E058", 3), ("0010E078", 2)):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x0010DF50, 0)
            tc.set_args(*([0x01C02000] * args_n))
            self.assertOracleMatch(addr, tc)

        # 0010E0A0 (sceSifGetIopAddr) & 0010E190 (sceSifSetIopAddr)
        for addr in ("0010E0A0", "0010E190"):
            for r1, mode, rpc_r in ((-1, 0, 0), (0, 0, 0), (0, 1, 0), (0, 2, 0), (0, 3, 0), (0, 2, -1)):
                tc = TestCase.synthetic(load_vu0=False)
                _stub_ret(tc, 0x0010D9A0, r1)
                _stub_ret(tc, 0x0010C5C0, rpc_r)
                tc.write_u32(0x001F9D80, 0x11223344)
                buf = tc.alloc(16, align=8)
                tc.write_u32(buf, 0x55667788)
                tc.set_args(0x00010000, buf, mode)
                self.assertOracleMatch(addr, tc)

        # 0010E3A0 (sceSifIsAliveIop)
        for reg_val in (0, 0x10000):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret_u32(tc, 0x001097B0, reg_val)
            self.assertOracleMatch("0010E3A0", tc)

    # ------------------------------------------------------------------
    # 4. libpad (14 functions: 0010E640..0010F850)
    # ------------------------------------------------------------------
    def test_libpad_functions(self):
        """0010E640, 0010E820, 0010EA88, 0010EBA0, 0010EBF0, 0010ECE8, 0010EF30,
        0010F488, 0010F598, 0010F5F0, 0010F648, 0010F718, 0010F780, 0010F850."""
        # 0010E640 (scePadInit): version match (0x400) & version mismatch (0x301, dbg=1)
        for ver, dbg in ((0x400, 0), (0x301, 1), (0x301, 0)):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x0010C3F0, 0)
            _stub_ret(tc, 0x0010F7E8, ver)
            _stub_ret(tc, 0x0010E780, 1)
            _stub_ret(tc, 0x0011A8C8, 0)
            tc.write_u32(0x001FA040 + 0x24, 1)
            tc.write_u32(0x001FA040 + 0x4C, 1)
            tc.write_u32(0x001DBFA4, dbg)
            tc.set_args(0)
            self.assertOracleMatch("0010E640", tc)

        # 0010E820 (scePadEnd)
        for rpc_r, res_v in ((-1, 1), (0, 1), (0, 0)):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x0010C5C0, rpc_r)
            tc.write_u32(0x001FA38C, res_v)
            tc.write_u32(0x001DBFA0, 1)
            self.assertOracleMatch("0010E820", tc)

        # 0010EA88 (scePadPortClose)
        for st, rpc_r in ((0, 0), (1, -1), (1, 0)):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x0010C5C0, rpc_r)
            tc.write_u32(0x001FA0A0, st)
            tc.write_u32(0x001FA38C, 1)
            tc.set_args(0, 0)
            self.assertOracleMatch("0010EA88", tc)

        # 0010EBA0 (scePadGetFrameCount) & 0010EBF0 (scePadRead)
        for addr in ("0010EBA0", "0010EBF0"):
            for st in (0, 1):
                tc = TestCase.synthetic(load_vu0=False)
                pad_st = tc.alloc(0x80, align=16)
                tc.write_u32(pad_st + 0x58, 1234)
                tc.write_u32(pad_st + 0x60, 32)
                _stub_ret_u32(tc, 0x0010EB40, pad_st)
                tc.write_u32(0x001FA090 + 0x10, st)
                out = tc.alloc(0x40, align=16)
                tc.set_args(0, 0, out)
                self.assertOracleMatch(addr, tc)

        # 0010ECE8 (scePadStateIntToStr)
        for st in (0, 7, 8):
            tc = TestCase.synthetic(load_vu0=False)
            buf = tc.alloc(32, align=8)
            tc.set_args(st, buf)
            self.assertOracleMatch("0010ECE8", tc)

        # 0010EF30 (scePadInfoComb): all guard exits & switch values -1, 0, 1, 2, 9
        for st, p72, p64, cid, val in (
            (0, 1, 2, 0, 0), (1, 0, 2, 0, 0), (1, 1, 1, 0, 0),
            (1, 1, 2, -1, 0), (1, 1, 2, 5, 0),
            (1, 1, 2, 0, -1), (1, 1, 2, 0, 0), (1, 1, 2, 0, 1), (1, 1, 2, 0, 2), (1, 1, 2, 0, 9),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            pad = tc.alloc(0x80, align=16)
            tc.write_u8(pad + 0x72, p72)
            tc.write_u8(pad + 0x64, p64)
            tc.write_u8(pad + 0x6B, 3)
            tc.write_bytes(pad + 0x40, bytes([11, 22, 33, 44]))
            _stub_ret_u32(tc, 0x0010EB40, pad)
            tc.write_u32(0x001FA090 + 0x10, st)
            tc.set_args(0, 0, cid & 0xFFFFFFFF, val & 0xFFFFFFFF)
            self.assertOracleMatch("0010EF30", tc)

        # 0010F488, 0010F598, 0010F5F0, 0010F648, 0010F718, 0010F780, 0010F850
        for rpc_r, st_v in ((-1, 1), (0, 1), (0, 0)):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x0010C5C0, rpc_r)
            _stub_ret(tc, 0x0010ED20, 0)
            tc.write_u32(0x001FA380 + 0x10, st_v)
            tc.set_args(0, 0, 0xFFF)
            self.assertOracleMatch("0010F488", tc)

            tc_v = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc_v, 0x0010C5C0, rpc_r)
            _stub_ret(tc_v, 0x0010ED20, 0)
            tc_v.write_u32(0x001FA380 + 0x1C, st_v)
            vref = tc_v.alloc_bytes(bytes(range(16)))
            tc_v.set_args(0, 0, vref)
            self.assertOracleMatch("0010F648", tc_v)

        for addr in ("0010F598", "0010F5F0"):
            for st in (0, 1):
                tc = TestCase.synthetic(load_vu0=False)
                _stub_ret(tc, 0x0010F488, 1)
                tc.write_u32(0x001FA090 + 0x10, st)
                tc.set_args(0, 0)
                self.assertOracleMatch(addr, tc)

        for addr, args in (("0010F718", ()), ("0010F780", (0,)), ("0010F850", (2,))):
            for rpc_r in (-1, 0):
                tc = TestCase.synthetic(load_vu0=False)
                _stub_ret(tc, 0x0010C5C0, rpc_r)
                tc.write_u32(0x001FA380 + 0x08, 1)
                tc.write_u32(0x001FA380 + 0x0C, 2)
                if args:
                    tc.set_args(*args)
                self.assertOracleMatch(addr, tc)

    # ------------------------------------------------------------------
    # 5. libcdvd (24 functions) & libmc (3 functions)
    # ------------------------------------------------------------------
    def test_libcdvd_and_libmc_functions(self):
        """0010FA18..001124D0 (24 CDVD functions) & 00112630..00112840 (3 MC functions)."""
        # 0010FA18 (_Cdvd_cbLoop): infinite thread loop — test normal callback + code 11 + exit (-1)
        tc_cb = TestCase.synthetic(load_vu0=False)
        cb_fn = tc_cb.alloc(16, align=16)
        _stub_ret(tc_cb, cb_fn, 0)
        _stub_ret(tc_cb, 0x0011A8C8, 0)
        _stub_ret(tc_cb, 0x0010FE80, 1)
        # WaitSema sets D_001DC038 = -1 on call 1 (second iteration), so ExitDeleteThread (001091E0) halts!
        cnt = tc_cb.alloc(8, align=4)
        tc_cb.write_u32(cnt, 0)
        hi_c, lo_c = (cnt >> 16) & 0xFFFF, cnt & 0xFFFF
        wait_code = [
            0x3C080000 | hi_c, 0x35080000 | lo_c, 0x8D090000,
            0x252A0001, 0xAD0A0000,
            0x11200004, 0x00000000,      # beqz $t1, +4 (first call: skip all 3 store insns)
            0x3C0B001E,                  # lui $t3, 0x1E
            0x240CFFFF,                  # addiu $t4, $zero, -1
            0xAD6CC038,                  # sw $t4, -0x3FC8($t3) -> D_001DC038 = -1
            0x03E00008, 0x0000102D,
        ]
        for i, w in enumerate(wait_code):
            tc_cb.write_u32(0x001093E0 + i * 4, w)
        # ExitDeleteThread jumps to RET_MAGIC
        hi_m, lo_m = (dt.RET_MAGIC >> 16) & 0xFFFF, dt.RET_MAGIC & 0xFFFF
        tc_cb.write_u32(0x001091E0 + 0, 0x3C190000 | hi_m)
        tc_cb.write_u32(0x001091E0 + 4, 0x37390000 | lo_m)
        tc_cb.write_u32(0x001091E0 + 8, 0x03200008)
        tc_cb.write_u32(0x001091E0 + 12, 0x00000000)
        tc_cb.write_u32(0x001DC038, 1)
        tc_cb.write_u32(0x001DBFE8, 1)
        tc_cb.write_u32(0x001DC034, cb_fn)
        tc_cb.write_u32(0x001DC03C, 11)
        res_cb = run_oracle("0010FA18", tc_cb)
        self.assertEqual(res_cb.read_u32(0x001DC038, "orig"), 0)
        self.assertEqual(res_cb.read_u32(0x001DC038, "c"), 0)
        self.assertGreaterEqual(len(res_cb.orig_pcs), 40)

        # 0010FD58 (sceCdIntToPos): LSN 0, 75, 4500, 300000
        for lsn in (0, 75, 4500, 300000):
            tc = TestCase.synthetic(load_vu0=False)
            pos = tc.alloc(16, align=8)
            tc.set_args(lsn, pos)
            self.assertOracleMatch("0010FD58", tc)

        # 0010FE80 (PowerOffCB): already bound (>=0) & needs bind (<0, bound immediately)
        for d0c, rpc_r in ((0, 0), (0, -1), (-1, 0)):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x0010BD60, 0)
            _stub_ret(tc, 0x0010C3F0, 0)
            _stub_ret(tc, 0x0010C5C0, rpc_r)
            tc.write_u32(0x001DC00C, d0c & 0xFFFFFFFF)
            tc.write_u32(0x001FA4E0 + 0x24, 1)
            self.assertOracleMatch("0010FE80", tc)

        # 001109A0 (sceCdReadIOPm), 00110D70 (sceCdSeek), 00110E40 (sceCdStandby), 00110EF0 (sceCdStop)
        for st, lk, rpc_r, dbg in ((6, 1, 0, 0), (0, 0, 0, 0), (0, 1, -1, 0), (0, 1, 0, 1)):
            for addr in ("001109A0", "00110D70", "00110E40", "00110EF0"):
                tc = TestCase.synthetic(load_vu0=False)
                _stub_ret(tc, 0x00110428, st)
                _stub_ret(tc, 0x001102B8, lk)
                _stub_ret(tc, 0x0010BCB0, 0)
                _stub_ret(tc, 0x0010C5C0, rpc_r)
                _stub_ret(tc, 0x001093C0, 0)
                _stub_ret(tc, 0x0011A8C8, 0)
                tc.write_u32(0x001DBFE8, dbg)
                if addr == "001109A0":
                    mode = tc.alloc_bytes(bytes([5, 1, 0, 0]))
                    tc.set_args(100, 4, 0x00080000, mode)
                elif addr == "00110D70":
                    tc.set_args(250)
                self.assertOracleMatch(addr, tc)

        # 00110AE0 (sceCdGetToc): lock==0, rpc fail, 1KB TOC (flag==0), 2KB+16B TOC (flag!=0)
        for lk, rpc_r, big_flag in ((0, 0, 0), (1, -1, 0), (1, 0, 0), (1, 0, 1)):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x001102B8, lk)
            _stub_ret(tc, 0x0010BCB0, 0)
            _stub_ret(tc, 0x0010C5C0, rpc_r)
            _stub_ret(tc, 0x001093C0, 0)
            tc.write_u32(0x001FA480, 1)
            tc.write_u32(0x001FA484, big_flag)
            toc = tc.alloc(0x820, align=16)
            tc.set_args(toc)
            self.assertOracleMatch("00110AE0", tc)

        # 001117B0, 00111A50, 00111B28, 00111CD0, 00111D90, 00112088
        for lk, rpc_r, dbg in ((0, 0, 0), (1, -1, 0), (1, 0, 1)):
            for addr in ("001117B0", "00111A50", "00111B28", "00111CD0", "00111D90", "00112088"):
                tc = TestCase.synthetic(load_vu0=False)
                _stub_ret(tc, 0x00111160, lk)
                _stub_ret(tc, 0x0010BCB0, 0)
                _stub_ret(tc, 0x0010C5C0, rpc_r)
                _stub_ret(tc, 0x001093C0, 0)
                _stub_ret(tc, 0x0011A8C8, 0)
                tc.write_u32(0x001DBFE8, dbg)
                tc.write_u32(0x001FB440, 1)
                tc.write_u32(0x001FB444, 0x22)
                if addr in ("00111A50", "00111B28"):
                    tc.set_args(tc.alloc(32, align=8), tc.alloc(8, align=4))
                elif addr == "00111CD0":
                    tc.set_args(30)
                elif addr == "00111D90":
                    tc.set_args(tc.alloc(16, align=8))
                elif addr == "00112088":
                    tc.set_args(1, tc.alloc(8, align=4))
                self.assertOracleMatch(addr, tc)

        # 00111E88 (sceCdApplyNCmd)
        for d14, dbg in ((0, 0), (-1, 1)):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x001093E0, 0)
            _stub_ret(tc, 0x001093C0, 0)
            _stub_ret(tc, 0x00111050, 0)
            _stub_ret(tc, 0x0011A8C8, 0)
            _stub_ret(tc, 0x0010BD60, 0)
            _stub_ret(tc, 0x0010C3F0, 0)
            _stub_ret(tc, 0x0010BCB0, 0)
            _stub_ret(tc, 0x0010C5C0, 0)
            tc.write_u32(0x001DBFE8, dbg)
            tc.write_u32(0x001DC014, d14 & 0xFFFFFFFF)
            tc.write_u32(0x001FA700 + 0x24, 1)
            in_b = tc.alloc_bytes(b"\x01\x02\x03\x04")
            tc.set_args(0x10, in_b, 4)
            self.assertOracleMatch("00111E88", tc)

        # CDVD stream wrappers: 00112170, 001121A0, 001121D8, 00112208, 001123E0, 00112430, 00112488
        for addr, args in (
            ("00112170", (16, 4, 0x00500000)),
            ("001121A0", (100, 0x001DC040)),
            ("001121D8", (200,)),
            ("00112208", (300,)),
            ("001123E0", ()),
            ("00112430", ()),
            ("00112488", ()),
        ):
            for dbg in (0, 1):
                tc = TestCase.synthetic(load_vu0=False)
                _stub_ret(tc, 0x001124D0, 1)
                _stub_ret(tc, 0x0011A8C8, 0)
                tc.write_u32(0x001DBFE8, dbg)
                if args:
                    tc.set_args(*args)
                self.assertOracleMatch(addr, tc)

        # 00112270 (sceCdStRead): inactive, mode==0, mode==1 multi-chunk, mode==1 error stall
        for active, mode, seq, dbg in (
            (0, 0, [0], 1),
            (1, 0, [0x00020004], 0),
            (1, 1, [0x00000002, 0x00000002], 1),
            (1, 1, [0x00050000], 1),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x0010BCB0, 0)
            _stub_ret(tc, 0x0011A8C8, 0)
            cnt = tc.alloc(8, align=4)
            _stub_seq_ret(tc, 0x001124D0, cnt, seq)
            tc.write_u32(0x001DC030, active)
            tc.write_u32(0x001DBFE8, dbg)
            buf = tc.alloc(0x2800, align=16)
            err = tc.alloc(8, align=4)
            tc.set_args(4, buf, mode, err)
            self.assertOracleMatch("00112270", tc)

        # 001124D0 (sceCdStream)
        for lk, has_a4, rpc_r, dbg in ((0, False, 0, 0), (1, False, -1, 0), (1, True, 0, 1)):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x001102B8, lk)
            _stub_ret(tc, 0x0011A8C8, 0)
            _stub_ret(tc, 0x0010BCB0, 0)
            _stub_ret(tc, 0x0010C5C0, rpc_r)
            _stub_ret(tc, 0x001093C0, 0)
            tc.write_u32(0x001DBFE8, dbg)
            tc.write_u32(0x001FA480, 0x00000004)
            m = tc.alloc_bytes(bytes([5, 1, 0, 0])) if has_a4 else 0
            tc.set_args(0, 4, 0x00500000, 2, m)
            self.assertOracleMatch("001124D0", tc)

        # libmc: 00112630 (sceMcInit), 001127B0, 00112840
        for rpc_r, v1, v2 in ((-1, 0x300, 0x300), (0, 0x200, 0x300), (0, 0x20A, 0x200), (0, 0x20A, 0x20E)):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x0010BD60, 0)
            _stub_ret(tc, 0x0010C3F0, 0)
            _stub_ret(tc, 0x0010C5C0, rpc_r)
            _stub_ret(tc, 0x0011A8C8, 0)
            tc.write_u32(0x001FBA80 + 0x24, 1)
            tc.write_u32(0x001FD040 + 0, 0)
            tc.write_u32(0x001FD040 + 4, v1)
            tc.write_u32(0x001FD040 + 8, v2)
            self.assertOracleMatch("00112630", tc)

        for busy, bound, rpc_r in ((1, 1, 0), (0, 0, 0), (0, 1, -1), (0, 1, 0)):
            for addr in ("001127B0", "00112840"):
                tc = TestCase.synthetic(load_vu0=False)
                _stub_ret(tc, 0x0010C5C0, rpc_r)
                tc.write_u32(0x001DC058, busy)
                tc.write_u32(0x001FBA80 + 0x24, bound)
                tc.write_u32(0x001FD040, 2)
                tc.set_args(1)
                self.assertOracleMatch(addr, tc)


if __name__ == "__main__":
    unittest.main()
