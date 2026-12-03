"""Bit-exact synthetic unit tests for ALL 32 remaining libc, newlib stdio, mprec,
and IEEE-754 soft-float pure-C functions (00116678..00120140).

Functions tested (32 total):
  - Syscall errno wrappers: 00116678 (_close_r), 00118878 (_lseek_r),
                            0011A918 (_read_r), 0011CC70 (_write_r)
  - Newlib stdio/heap:      00117AC8 (fflush), 00117C28 (__sfmoreglue),
                            00117C98 (__sfp), 00118148 (_malloc_trim_r),
                            00118788 (_setlocale_r), 001188D8 (__smakebuf),
                            0011A9D8 (_sprintf_r), 0011AAB0 (__sread),
                            0011AB18 (__swrite), 0011AB98 (__sseek),
                            0011AC00 (__sclose), 0011B398 (__sbprintf)
  - Mprec BigInt / dtoa:    00119A58 (_s2b), 0011A050 (_lshift),
                            0011A458 (_b2d), 0011A818 (_mprec_log10)
  - Soft-float (f64/f32):   0011D4D0 (__fixunsdfdi), 0011D5C0 (__floatdidf),
                            0011F4A8 (dptoul), 0011F7A8 (_fpadd_parts),
                            0011F9E0 (fpadd), 0011FA38 (fpsub),
                            0011FC98 (fpdiv), 0011FDF8 (__fpcmp_parts_f),
                            0011FF10 (fpcmp), 0011FF60 (sitofp),
                            00120018 (fptosi), 00120140 (__negsf2)
"""
from __future__ import annotations

import struct
import unittest

from tests.oracle import OracleTestCase, TestCase, f32_bits, f64_bits


def _stub_ret(tc: TestCase, addr: int, val: int = 0) -> None:
    tc.write_u32(addr, 0x03E00008)
    tc.write_u32(addr + 4, 0x24020000 | (val & 0xFFFF))


def _stub_ret_u32(tc: TestCase, addr: int, val: int) -> None:
    tc.write_u32(addr, 0x3C020000 | ((val >> 16) & 0xFFFF))
    tc.write_u32(addr + 4, 0x03E00008)
    tc.write_u32(addr + 8, 0x34420000 | (val & 0xFFFF))


def _stub_set_errno_and_ret(tc: TestCase, addr: int, errno_val: int, ret_val: int) -> None:
    # lui $t0, 0x25; addiu $t1, $zero, errno_val; sw $t1, -0x5020($t0); jr $ra; addiu $v0, $zero, ret_val
    tc.write_u32(addr + 0, 0x3C080025)
    tc.write_u32(addr + 4, 0x24090000 | (errno_val & 0xFFFF))
    tc.write_u32(addr + 8, 0xAD09AFE0)
    tc.write_u32(addr + 12, 0x03E00008)
    tc.write_u32(addr + 16, 0x24020000 | (ret_val & 0xFFFF))


def _stub_seq_ret_u32(tc: TestCase, addr: int, counter_addr: int, values: list[int]) -> None:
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


class TestUnsampledCLibcAndSoftFloat(OracleTestCase):

    # ------------------------------------------------------------------
    # 1. Syscall errno wrappers (_close_r, _lseek_r, _read_r, _write_r)
    # ------------------------------------------------------------------
    def test_reent_errno_wrappers(self):
        """00116678 (_close_r), 00118878 (_lseek_r), 0011A918 (_read_r), 0011CC70 (_write_r)."""
        for addr, callee in (
            ("00116678", 0x001099E0),
            ("00118878", 0x001099F0),
            ("0011A918", 0x00109940),
            ("0011CC70", 0x001098C0),
        ):
            for ret_v, err_v in ((0, 0), (-1, 0), (-1, 22)):
                tc = TestCase.synthetic(load_vu0=False)
                _stub_set_errno_and_ret(tc, callee, err_v, ret_v)
                err_out = tc.alloc(16, align=4)
                tc.write_u32(err_out, 0x77)
                tc.set_args(err_out, 3, 0x100, 16)
                self.assertOracleMatch(addr, tc)

    # ------------------------------------------------------------------
    # 2. Newlib stdio & heap helpers
    # ------------------------------------------------------------------
    def test_fflush_00117AC8(self):
        """00117AC8 (fflush): NULL stream, target init, non-write stream, buffered write
        (multi-chunk success + write error setting __SERR 0x40), unbuffered/line-buffered."""
        # Case 1: stream == NULL -> walks all streams via 001186F0
        tc_null = TestCase.synthetic(load_vu0=False)
        _stub_ret(tc_null, 0x001186F0, 0)
        tc_null.set_args(0)
        self.assertOracleMatch("00117AC8", tc_null)

        # Case 2..5: non-NULL stream combinations
        for target_null, init_done, flags, pending, write_ret in (
            (True, 0, 0x0008, 12, 6),      # partial writes -> loop 2x -> success
            (False, 1, 0x0009, 8, -1),     # flags&3!=0, write error -> sets 0x40, returns -1
            (False, 1, 0x0004, 0, 0),      # not write mode -> no-op
            (False, 1, 0x0008, 0, 0),      # write mode, 0 pending bytes
        ):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x00117D98, 0)
            target = tc.alloc(0x60, align=8)
            tc.write_u32(target + 0x38, init_done)
            tc.write_u32(0x001DC34C, target)

            write_fn = tc.alloc(16, align=16)
            _stub_ret(tc, write_fn, write_ret)

            buf = tc.alloc(64, align=16)
            fp = tc.alloc(0x60, align=8)
            tc.write_u32(fp + 0x00, buf + pending)
            tc.write_u16(fp + 0x0C, flags)
            tc.write_u32(fp + 0x10, buf)
            tc.write_u32(fp + 0x14, 64)
            tc.write_u32(fp + 0x1C, 0x1234)
            tc.write_u32(fp + 0x24, write_fn)
            tc.write_u32(fp + 0x54, 0 if target_null else target)
            tc.set_args(fp)
            self.assertOracleMatch("00117AC8", tc)

    def test_sfmoreglue_and_sfp_00117C28_00117C98(self):
        """00117C28 (__sfmoreglue) & 00117C98 (__sfp): alloc success/NULL, free slot,
        chain walk, extend success, and ENOMEM."""
        # 00117C28: malloc succeeds vs fails
        for ok in (True, False):
            tc = TestCase.synthetic(load_vu0=False)
            mem = tc.alloc(0x200, align=16) if ok else 0
            _stub_ret_u32(tc, 0x00118CB8, mem)
            tc.set_args(0x01C01000, 3)
            self.assertOracleMatch("00117C28", tc)

        # 00117C98:
        # (a) free slot in initial glue (with _cleanup == NULL -> calls 00117D98)
        tc1 = TestCase.synthetic(load_vu0=False)
        _stub_ret(tc1, 0x00117D98, 0)
        reent = tc1.alloc(0x200, align=8)
        iobs = tc1.alloc(2 * 0x58, align=8)
        tc1.write_u16(iobs + 0x0C, 1)  # slot 0 busy
        tc1.write_u16(iobs + 0x58 + 0x0C, 0)  # slot 1 free
        tc1.write_u32(reent + 0x38, 0)
        tc1.write_u32(reent + 0x1D8 + 0x00, 0)
        tc1.write_u32(reent + 0x1D8 + 0x04, 2)
        tc1.write_u32(reent + 0x1D8 + 0x08, iobs)
        tc1.set_args(reent)
        self.assertOracleMatch("00117C98", tc1)

        # (b) all slots busy -> extends via 00117C28 returning new glue with free slot
        tc2 = TestCase.synthetic(load_vu0=False)
        reent2 = tc2.alloc(0x200, align=8)
        iobs2 = tc2.alloc(0x58, align=8)
        tc2.write_u16(iobs2 + 0x0C, 1)
        tc2.write_u32(reent2 + 0x38, 1)
        tc2.write_u32(reent2 + 0x1D8 + 0x04, 1)
        tc2.write_u32(reent2 + 0x1D8 + 0x08, iobs2)
        glue_new = tc2.alloc(0x10 + 0x58, align=8)
        tc2.write_u32(glue_new + 0x04, 1)
        tc2.write_u32(glue_new + 0x08, glue_new + 0x10)
        _stub_ret_u32(tc2, 0x00117C28, glue_new)
        tc2.set_args(reent2)
        self.assertOracleMatch("00117C98", tc2)

        # (c) extend fails (NULL) -> sets _errno = 12 (ENOMEM), returns NULL
        tc3 = TestCase.synthetic(load_vu0=False)
        reent3 = tc3.alloc(0x200, align=8)
        iobs3 = tc3.alloc(0x58, align=8)
        tc3.write_u16(iobs3 + 0x0C, 1)
        tc3.write_u32(reent3 + 0x38, 1)
        tc3.write_u32(reent3 + 0x1D8 + 0x04, 1)
        tc3.write_u32(reent3 + 0x1D8 + 0x08, iobs3)
        _stub_ret_u32(tc3, 0x00117C28, 0)
        tc3.set_args(reent3)
        self.assertOracleMatch("00117C98", tc3)

    def test_malloc_trim_setlocale_smakebuf(self):
        """00118148 (_malloc_trim_r), 00118788 (_setlocale_r), 001188D8 (__smakebuf)."""
        # 00118148: too small (<0x1000), sbrk trim succeeds (1), sbrk trim fails (-1 -> resync)
        for top_sz, sbrk_seq in (
            (0x0800, [0x01C10800]),
            (0x4000, [0x01C14000, 0x01C11000]),
            (0x4000, [0x01C14000, 0xFFFFFFFF, 0x01C13000]),
            (0x4000, [0x01C19999]),  # brk mismatch
        ):
            tc = TestCase.synthetic(load_vu0=False)
            top = 0x01C10000
            tc.write_u32(top + 4, top_sz | 1)
            tc.write_u32(0x001DC370, top)
            tc.write_u32(0x001DC780, 0x01C00000)
            tc.write_u32(0x001DC798, 0x14000)
            _stub_ret(tc, 0x00119858, 0)
            _stub_ret(tc, 0x00119860, 0)
            cnt = tc.alloc(8, align=4)
            _stub_seq_ret_u32(tc, 0x0011A978, cnt, sbrk_seq)
            tc.set_args(0x01C01000, 0x100)
            self.assertOracleMatch("00118148", tc)

        # 00118788 (_setlocale_r): NULL, "C", "", and invalid "fr_FR"
        for loc in (None, b"C", b"", b"fr_FR"):
            tc = TestCase.synthetic(load_vu0=False)
            reent = tc.alloc(0x40, align=8)
            loc_ptr = tc.alloc_cstr(loc) if loc is not None else 0
            tc.set_args(reent, 2, loc_ptr)
            self.assertOracleMatch("00118788", tc)

        # 001188D8 (__smakebuf): unbuffered flag (2), regular file + seek_fn==__sseek,
        # char-device tty (0x2000), stat fail, and malloc NULL fallback
        for flags, fd, stat_ret, st_mode, seek_match, malloc_ok in (
            (0x0002, 1, 0, 0, False, True),
            (0x0000, 1, 0, 0x8000, True, True),
            (0x0000, 1, 0, 0x2000, False, True),
            (0x0000, -1, -1, 0, False, False),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            ext = tc.alloc(0x60, align=8)
            fp = tc.alloc(0x60, align=8)
            tc.write_u16(fp + 0x0C, flags)
            tc.write_s16(fp + 0x0E, fd)
            tc.write_u32(fp + 0x28, 0x0011AB98 if seek_match else 0x00110000)
            tc.write_u32(fp + 0x54, ext)
            # Stub 001182B8 (fstat_r): writes st_mode to sb+4 ($a2+4) and returns stat_ret
            tc.write_u32(0x001182B8 + 0, 0x3C080000 | ((st_mode >> 16) & 0xFFFF))
            tc.write_u32(0x001182B8 + 4, 0x35080000 | (st_mode & 0xFFFF))
            tc.write_u32(0x001182B8 + 8, 0xACC80004)  # sw $t0, 4($a2)
            tc.write_u32(0x001182B8 + 12, 0x03E00008)
            tc.write_u32(0x001182B8 + 16, 0x24020000 | (stat_ret & 0xFFFF))
            buf = tc.alloc(0x400, align=16) if malloc_ok else 0
            _stub_ret_u32(tc, 0x00118CB8, buf)
            tc.set_args(fp)
            self.assertOracleMatch("001188D8", tc)

    def test_stdio_rwsc_and_printf_helpers(self):
        """0011A9D8 (_sprintf_r), 0011AAB0 (__sread), 0011AB18 (__swrite),
        0011AB98 (__sseek), 0011AC00 (__sclose), 0011B398 (__sbprintf)."""
        # 0011A9D8 (_sprintf_r): real formatting via 0011B450
        tc_sp = TestCase.synthetic(load_vu0=False)
        reent = tc_sp.alloc(0x200, align=8)
        out = tc_sp.alloc(128, align=8)
        fmt = tc_sp.alloc_cstr(b"hi=%d hex=%x")
        tc_sp.set_args(reent, out, fmt, -42, 0xCAFE)
        self.assertOracleMatch("0011A9D8", tc_sp)

        # 0011AAB0 (__sread): success (+16) and error (-1 clears 0x1000)
        for ret_v in (16, -1):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x0011A918, ret_v)
            fp = tc.alloc(0x60, align=8)
            buf = tc.alloc(32, align=8)
            tc.write_u16(fp + 0x0C, 0x1004)
            tc.write_s16(fp + 0x0E, 3)
            tc.write_u32(fp + 0x50, 100)
            tc.write_u32(fp + 0x54, 0x1234)
            tc.set_args(fp, buf, 16)
            self.assertOracleMatch("0011AAB0", tc)

        # 0011AB18 (__swrite): normal and append (flags & 0x100 -> calls seek)
        for flags in (0x1008, 0x1108):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x00118878, 50)
            _stub_ret(tc, 0x0011CC70, 8)
            fp = tc.alloc(0x60, align=8)
            buf = tc.alloc(32, align=8)
            tc.write_u16(fp + 0x0C, flags)
            tc.write_s16(fp + 0x0E, 4)
            tc.write_u32(fp + 0x54, 0x5678)
            tc.set_args(fp, buf, 8)
            self.assertOracleMatch("0011AB18", tc)

        # 0011AB98 (__sseek): success (>=0 sets 0x1000) and error (-1 clears 0x1000)
        for ret_v in (256, -1):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x00118878, ret_v)
            fp = tc.alloc(0x60, align=8)
            tc.write_u16(fp + 0x0C, 0x1004)
            tc.write_s16(fp + 0x0E, 2)
            tc.write_u32(fp + 0x54, 0x9999)
            tc.set_args(fp, 256, 0)
            self.assertOracleMatch("0011AB98", tc)

        # 0011AC00 (__sclose)
        tc_cl = TestCase.synthetic(load_vu0=False)
        _stub_ret(tc_cl, 0x00116678, 0)
        fp = tc_cl.alloc(0x60, align=8)
        tc_cl.write_s16(fp + 0x0E, 5)
        tc_cl.write_u32(fp + 0x54, 0x2222)
        tc_cl.set_args(fp)
        self.assertOracleMatch("0011AC00", tc_cl)

        # 0011B398 (__sbprintf): success, vfprintf error (<0), fflush error (!=0), and SERR propagation
        for vfp_ret, ff_ret, in_flags in (
            (10, 0, 0x000A),
            (-1, 0, 0x000A),
            (10, -1, 0x004A),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            _stub_ret(tc, 0x0011B450, vfp_ret)
            _stub_ret(tc, 0x00117AC8, ff_ret)
            fp = tc.alloc(0x60, align=8)
            tc.write_u16(fp + 0x0C, in_flags)
            tc.write_u16(fp + 0x0E, 1)
            tc.write_u32(fp + 0x1C, 0x1111)
            tc.write_u32(fp + 0x24, 0x2222)
            tc.write_u32(fp + 0x54, 0x3333)
            fmt = tc.alloc_cstr(b"%d")
            ap = tc.alloc(16, align=8)
            tc.set_args(fp, fmt, ap)
            self.assertOracleMatch("0011B398", tc)

    # ------------------------------------------------------------------
    # 3. Mprec BigInt / dtoa helpers (_s2b, _lshift, _b2d, _mprec_log10)
    # ------------------------------------------------------------------
    def test_mprec_bigint_helpers(self):
        """00119A58 (_s2b), 0011A050 (_lshift), 0011A458 (_b2d), 0011A818 (_mprec_log10)."""
        # 00119A58 (_s2b): nd0 < 10 vs nd0 >= 10, with trailing digits nd > nd0
        for digits, nd0, nd in (
            (b"123456789.1234", 9, 13),
            (b"123456789012.3456789012", 12, 22),
            (b"123456789", 9, 9),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            b_buf = tc.alloc(0x100, align=8)
            _stub_ret_u32(tc, 0x00119868, b_buf)
            _stub_ret_u32(tc, 0x00119940, b_buf)
            s_ptr = tc.alloc_cstr(digits)
            tc.set_args(0x01C01000, s_ptr, nd0, nd, 123456789)
            self.assertOracleMatch("00119A58", tc)

        # 0011A050 (_lshift): shift==32 (s==0, z>0), shift==5 (s!=0, carry==0),
        # shift==37 (s!=0, z>0, carry!=0, maxwds growth)
        for shift, w0, w1, maxwds in (
            (32, 0x12345678, 0x00000001, 2),
            (5, 0x00001234, 0x00000001, 4),
            (37, 0xF0000001, 0x80000005, 1),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            b = tc.alloc(0x40, align=8)
            b_new = tc.alloc(0x80, align=8)
            tc.write_u32(b + 0x04, 1)       # k
            tc.write_u32(b + 0x08, maxwds)  # maxwds
            tc.write_u32(b + 0x10, 2)       # wds
            tc.write_u32(b + 0x14, w0)
            tc.write_u32(b + 0x18, w1)
            _stub_ret_u32(tc, 0x00119868, b_new)
            _stub_ret(tc, 0x00119910, 0)
            tc.set_args(0x01C01000, b, shift)
            self.assertOracleMatch("0011A050", tc)

        # 0011A458 (_b2d): lz < 11 (1-word & 2-word), lz == 11 (shift==0), lz > 11 (1/2/3-word)
        for words in (
            [0x80000001],                   # lz = 0 (<11), 1 word
            [0xABCDEF01, 0x20000005],       # lz = 2 (<11), 2 words
            [0x12345678, 0x00100005],       # lz = 11 (shift == 0)
            [0x00000005],                   # lz = 29 (>11), 1 word
            [0x11111111, 0x22222222, 0x00000080],  # lz = 24 (>11), 3 words
        ):
            tc = TestCase.synthetic(load_vu0=False)
            bn = tc.alloc(0x40, align=8)
            sh_out = tc.alloc(8, align=4)
            tc.write_u32(bn + 0x10, len(words))
            for i, w in enumerate(words):
                tc.write_u32(bn + 0x14 + i * 4, w)
            tc.set_args(bn, sh_out)
            self.assertOracleMatch("0011A458", tc)

        # 0011A818 (_mprec_log10): table lookup (0, 10, 23) and loop (>= 24: 24, 30)
        for n in (0, 10, 23, 24, 30):
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_args(n)
            self.assertOracleMatch("0011A818", tc)

    # ------------------------------------------------------------------
    # 4. IEEE-754 Soft-float: f64 <-> int64/u32 and f32 add/sub/div/cmp/conv/neg
    # ------------------------------------------------------------------
    def test_softfloat_double_int_conversions(self):
        """0011D4D0 (__fixunsdfdi), 0011D5C0 (__floatdidf), 0011F4A8 (dptoul)."""
        # 0011D4D0 (__fixunsdfdi): negative, 0, small, 32-bit, >2^32, >2^63 (high bit set), huge
        for d in (-5.0, 0.0, 42.9, 4294967295.0, 1e12, float(1 << 63) + 1e15, float("inf")):
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_args64(f64_bits(d))
            self.assertOracleMatch("0011D4D0", tc)

        # 0011D5C0 (__floatdidf): 0, pos small, low-word-sign-bit-set, neg, INT64_MIN, INT64_MAX
        for v in (
            0, 1, 0x0000000080000001, 0x0000000500000003,
            (-1) & 0xFFFFFFFFFFFFFFFF,
            (-123456789012345) & 0xFFFFFFFFFFFFFFFF,
            0x8000000000000000, 0x7FFFFFFFFFFFFFFF,
        ):
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_args64(v)
            self.assertOracleMatch("0011D5C0", tc)

        # 0011F4A8 (dptoul): 0, -0, NaN, -1.5, 0.5 (exp<0), 1.0, 123456.7, 2^31+100, 2^32+1, +inf
        for bits in (
            f64_bits(0.0), f64_bits(-0.0), 0x7FF8000000000000,
            f64_bits(-1.5), f64_bits(0.5), f64_bits(1.0),
            f64_bits(123456.7), f64_bits(2147483748.0), f64_bits(5e9),
            f64_bits(float("inf")),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_args64(bits)
            self.assertOracleMatch("0011F4A8", tc)

    def test_softfloat_f32_ops(self):
        """0011F7A8 (_fpadd_parts), 0011F9E0 (fpadd), 0011FA38 (fpsub), 0011FC98 (fpdiv),
        0011FDF8 (__fpcmp_parts_f), 0011FF10 (fpcmp), 0011FF60 (sitofp),
        00120018 (fptosi), 00120140 (__negsf2)."""
        nan_b = 0x7FC00000
        snan_b = 0x7FA00000
        pinf_b = 0x7F800000
        ninf_b = 0xFF800000
        pzero_b = 0x00000000
        nzero_b = 0x80000000
        subn_b = 0x00000005

        # 0011F9E0 (fpadd) & 0011FA38 (fpsub) — also thoroughly exercises 0011F7A8 (_fpadd_parts)!
        pairs_add = [
            (f32_bits(1.5), f32_bits(2.25)),
            (f32_bits(1.5), f32_bits(-2.25)),
            (f32_bits(-3.0), f32_bits(1.0)),
            (f32_bits(3.0), f32_bits(-3.0)),       # exact cancellation -> 0
            (f32_bits(1e15), f32_bits(1.0)),       # exp diff >= 32 (b shifted out)
            (f32_bits(1.0), f32_bits(1e15)),       # exp diff >= 32 (a shifted out)
            (f32_bits(16.0), f32_bits(0.125)),     # b_exp < a_exp (<32)
            (f32_bits(0.125), f32_bits(16.0)),     # a_exp < b_exp (<32)
            (f32_bits(1.000001), f32_bits(-1.0)),  # heavy cancellation normalize loop
            (pzero_b, f32_bits(5.0)),
            (f32_bits(5.0), nzero_b),
            (pzero_b, nzero_b),
            (nzero_b, nzero_b),
            (pinf_b, f32_bits(1.0)),
            (f32_bits(1.0), ninf_b),
            (pinf_b, pinf_b),
            (pinf_b, ninf_b),                      # Inf + (-Inf) -> NaN
            (nan_b, f32_bits(1.0)),
            (f32_bits(1.0), snan_b),
            (subn_b, subn_b),
        ]
        for a_b, b_b in pairs_add:
            tc_a = TestCase.synthetic(load_vu0=False)
            tc_a.set_fargs_bits(a_b, b_b)
            self.assertOracleMatch("0011F9E0", tc_a)

            tc_s = TestCase.synthetic(load_vu0=False)
            tc_s.set_fargs_bits(a_b, b_b)
            self.assertOracleMatch("0011FA38", tc_s)

        # Direct call to 0011F7A8 (_fpadd_parts) covering all special type combinations
        part_cases = [
            ((0, 0, 0, 0), (3, 0, 0, 0x40000000)),       # a NaN
            ((3, 0, 0, 0x40000000), (1, 0, 0, 0)),       # b NaN
            ((4, 0, 0, 0), (4, 1, 0, 0)),                # +Inf + -Inf
            ((4, 0, 0, 0), (4, 0, 0, 0)),                # +Inf + +Inf
            ((4, 0, 0, 0), (3, 0, 0, 0x40000000)),       # Inf + normal
            ((3, 0, 0, 0x40000000), (4, 1, 0, 0)),       # normal + Inf
            ((2, 1, 0, 0), (2, 1, 0, 0)),                # -0 + -0
            ((2, 0, 0, 0), (3, 0, 1, 0x40000000)),       # 0 + normal
            ((3, 0, 1, 0x40000000), (2, 0, 0, 0)),       # normal + 0
            ((3, 0, 2, 0x60000000), (3, 0, 2, 0x60000000)),  # mant overflow carry
            ((3, 1, 2, 0x40000000), (3, 0, 2, 0x40000100)),  # diff sign, a_sign!=0
            ((3, 0, 40, 0x40000000), (3, 0, 0, 0x40000000)), # diff >= 32 (b<a)
            ((3, 0, 0, 0x40000000), (3, 0, 40, 0x40000000)), # diff >= 32 (a<b)
        ]
        for pa, pb in part_cases:
            tc = TestCase.synthetic(load_vu0=False)
            p1 = tc.alloc_bytes(struct.pack("<iiiI", *pa))
            p2 = tc.alloc_bytes(struct.pack("<iiiI", *pb))
            pd = tc.alloc(16, align=8)
            tc.set_args(p1, p2, pd)
            self.assertOracleMatch("0011F7A8", tc)

        # 0011FC98 (fpdiv): normal, mantA<mantB, rounding tie, /0, 0/0, Inf/Inf, x/Inf, Inf/x, NaN
        for a_b, b_b in (
            (f32_bits(10.0), f32_bits(3.0)),
            (f32_bits(1.0), f32_bits(3.0)),        # mantA < mantB
            (f32_bits(-7.5), f32_bits(2.5)),
            (f32_bits(1.0), f32_bits(2.0)),
            (f32_bits(1.0), pzero_b),              # /0 -> Inf
            (pzero_b, pzero_b),                    # 0/0 -> NaN
            (pinf_b, pinf_b),                      # Inf/Inf -> NaN
            (f32_bits(5.0), pinf_b),               # x/Inf -> 0
            (pinf_b, f32_bits(-2.0)),              # Inf/x -> -Inf
            (nan_b, f32_bits(1.0)),
            (f32_bits(1.0), nan_b),
            (f32_bits(3.0), f32_bits(256.0 * 3.0 + 1.0)),  # rounding tie path
        ):
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_fargs_bits(a_b, b_b)
            self.assertOracleMatch("0011FC98", tc)

        # 0011FF10 (fpcmp) & 0011FDF8 (__fpcmp_parts_f): full ordering + special cases
        cmp_pairs = [
            (nan_b, f32_bits(1.0)), (f32_bits(1.0), nan_b),
            (pinf_b, pinf_b), (pinf_b, ninf_b), (ninf_b, pinf_b),
            (pinf_b, f32_bits(1.0)), (ninf_b, f32_bits(1.0)),
            (f32_bits(1.0), pinf_b), (f32_bits(1.0), ninf_b),
            (pzero_b, nzero_b), (pzero_b, f32_bits(1.0)), (pzero_b, f32_bits(-1.0)),
            (f32_bits(1.0), pzero_b), (f32_bits(-1.0), pzero_b),
            (f32_bits(1.0), f32_bits(-1.0)), (f32_bits(-1.0), f32_bits(1.0)),
            (f32_bits(4.0), f32_bits(2.0)), (f32_bits(2.0), f32_bits(4.0)),
            (f32_bits(-4.0), f32_bits(-2.0)), (f32_bits(-2.0), f32_bits(-4.0)),
            (f32_bits(1.5), f32_bits(1.25)), (f32_bits(1.25), f32_bits(1.5)),
            (f32_bits(-1.5), f32_bits(-1.25)), (f32_bits(-1.25), f32_bits(-1.5)),
            (f32_bits(1.5), f32_bits(1.5)),
        ]
        for a_b, b_b in cmp_pairs:
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_fargs_bits(a_b, b_b)
            self.assertOracleMatch("0011FF10", tc)
        # Direct 0011FDF8 coverage for every branch
        for pa, pb in (
            ((0, 0, 0, 0), (3, 0, 0, 1)),
            ((3, 0, 0, 1), (1, 0, 0, 0)),
            ((4, 0, 0, 0), (4, 1, 0, 0)),
            ((4, 1, 0, 0), (3, 0, 0, 1)),
            ((3, 0, 0, 1), (4, 0, 0, 0)),
            ((2, 0, 0, 0), (2, 1, 0, 0)),
            ((2, 0, 0, 0), (3, 1, 0, 1)),
            ((3, 1, 0, 1), (2, 0, 0, 0)),
            ((3, 0, 5, 10), (3, 1, 5, 10)),
            ((3, 0, 5, 10), (3, 0, 4, 10)),
            ((3, 1, 4, 10), (3, 1, 5, 10)),
            ((3, 0, 5, 20), (3, 0, 5, 10)),
            ((3, 1, 5, 10), (3, 1, 5, 20)),
            ((3, 0, 5, 10), (3, 0, 5, 10)),
        ):
            tc = TestCase.synthetic(load_vu0=False)
            p1 = tc.alloc_bytes(struct.pack("<IIiI", *pa))
            p2 = tc.alloc_bytes(struct.pack("<IIiI", *pb))
            tc.set_args(p1, p2)
            self.assertOracleMatch("0011FDF8", tc)

        # 0011FF60 (sitofp): 0, +1, -1, +123456, -123456, INT_MAX, INT_MIN
        for v in (0, 1, -1, 123456, -123456, 0x7FFFFFFF, -0x80000000):
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_args(v & 0xFFFFFFFF)
            self.assertOracleMatch("0011FF60", tc)

        # 00120018 (fptosi): 0, -0, NaN, 0.5, -0.5, 42.9, -42.9, +1e12, -1e12, +Inf, -Inf
        for b in (
            pzero_b, nzero_b, nan_b, f32_bits(0.5), f32_bits(-0.5),
            f32_bits(42.9), f32_bits(-42.9), f32_bits(1e12), f32_bits(-1e12),
            pinf_b, ninf_b,
        ):
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_fargs_bits(b)
            self.assertOracleMatch("00120018", tc)

        # 00120140 (__negsf2): +0, -0, +3.5, -3.5, +Inf, -Inf, NaN
        for b in (pzero_b, nzero_b, f32_bits(3.5), f32_bits(-3.5), pinf_b, ninf_b, nan_b):
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_fargs_bits(b)
            self.assertOracleMatch("00120140", tc)


if __name__ == "__main__":
    unittest.main()
