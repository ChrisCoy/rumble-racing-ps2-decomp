"""Unit & edge-case tests for Sony libmpeg / libipu MMI motion compensation and decoder routines.

Targets (all 16 half-pel MMI motion comp kernels + copy/add MMI + MV predictor + IPU/MPEG init):
- 00102ED8 _rix_000, 00102FE8 _rix_001 (UNSAMPLED), 00103170 _rix_010 (UNSAMPLED), 001032D8 _rix_011 (UNSAMPLED),
  001034D0 _rix_100, 00103628 _rix_101 (UNSAMPLED), 001037F8 _rix_110 (UNSAMPLED), 001039A8 _rix_111 (UNSAMPLED)
- 00102F50 _ri0_000, 001030A0 _ri0_001, 00103220 _ri0_010, 001033D0 _ri0_011,
  00103578 _ri0_100, 00103710 _ri0_101, 001038D8 _ri0_110, 00103AD0 _ri0_111
- 00103BE8 _copyAddRefImage, 00103C48 _copyRefImage (documented truncation regression)
- 00104BD0 mpeg_mv_predict (naked, positive/zero/negative motion vector wraparound)
- 00107168 sceMpegInit, 001081C8 _initSeq, 00108920 sceIpuStopDMA, 00108CD8 sceIpuInit
- 00101F40 _motionComp0, 00103CD0 _waitBdecOut, 001042B0 _sliceA0, 001050A0 _ipuVdec,
  00107CB8 _sceMpegFlush, 00107E10 _clearEach, 00108AA0 sceIpuRestartDMA
"""
from __future__ import annotations

import struct
import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples


# Luma 16-byte row half-pel motion compensation (_rix_XYZ)
RIX_FUNCS = [
    ("00102ED8", "_rix_000"),
    ("00102FE8", "_rix_001"),
    ("00103170", "_rix_010"),
    ("001032D8", "_rix_011"),
    ("001034D0", "_rix_100"),
    ("00103628", "_rix_101"),
    ("001037F8", "_rix_110"),
    ("001039A8", "_rix_111"),
]

# Chroma 8-byte row half-pel motion compensation (_ri0_XYZ)
RI0_FUNCS = [
    ("00102F50", "_ri0_000"),
    ("001030A0", "_ri0_001"),
    ("00103220", "_ri0_010"),
    ("001033D0", "_ri0_011"),
    ("00103578", "_ri0_100"),
    ("00103710", "_ri0_101"),
    ("001038D8", "_ri0_110"),
    ("00103AD0", "_ri0_111"),
]


def _make_mc_case(stride: int, dx: int, count1: int, count2: int, pattern_kind: str) -> TestCase:
    """Build a scratchpad-based libmpeg motion compensation context matching real game layout."""
    tc = TestCase.synthetic(load_vu0=False)
    # Scratchpad layout:
    #   src1 @ 0x70000100 (0x600 bytes)
    #   src2 @ 0x70000900 (0x600 bytes)
    #   dst  @ 0x70003000 (0x600 bytes, pre-filled with non-zero pattern)
    src1 = 0x70000100
    src2 = 0x70000900
    dst = 0x70003000

    if pattern_kind == "rounding_ties":
        # Alternating 0/1, 0x7F/0x80, 0xFE/0xFF to hit every carry/rounding boundary in paddb/paddh/psrlh
        pat1 = bytes([0x00, 0x01, 0x7F, 0x80, 0xFE, 0xFF, 0x55, 0xAA, 0x01, 0x02, 0x03, 0x04, 0xFC, 0xFD, 0xFE, 0xFF] * 96)
        pat2 = bytes([0x01, 0x00, 0x80, 0x7F, 0xFF, 0xFE, 0xAA, 0x55, 0xFF, 0x01, 0x01, 0x00, 0x03, 0x02, 0x01, 0x00] * 96)
    elif pattern_kind == "max_overflow":
        pat1 = bytes([0xFF] * 0x600)
        pat2 = bytes([0xFF] * 0x600)
    elif pattern_kind == "zeros":
        pat1 = bytes([0x00] * 0x600)
        pat2 = bytes([0x00] * 0x600)
    else:
        pat1 = bytes(((i * 53 + 17) & 0xFF) for i in range(0x600))
        pat2 = bytes(((i * 97 + 211) & 0xFF) for i in range(0x600))

    tc.write_bytes(src1, pat1[:0x600])
    tc.write_bytes(src2, pat2[:0x600])
    tc.write_bytes(dst, bytes(((i * 19 + 7) & 0xFF) for i in range(0x600)))

    ctx_bytes = struct.pack("<8I", dst, dx, count1, count2, stride, src1, src2, dst)
    ctx_ptr = tc.alloc_bytes(ctx_bytes, align=16, guard=16)
    tc.set_args(ctx_ptr)
    return tc


class TestMpegIpuMmi(OracleTestCase):
    def test_all_8_rix_luma_halfpel_mmi_kernels(self):
        """Test ALL 8 _rix_000..111 luma MMI kernels (incl. 6 unsampled) across rounding ties, max, zeros, split/single strips, and dx shifts."""
        configs = [
            ("ties_split_dx6", 6, 10, 6, "rounding_ties"),
            ("max_split_dx0", 0, 8, 8, "max_overflow"),
            ("zeros_single_dx1", 1, 16, 0, "zeros"),
            ("pseudo_split_dx15", 15, 5, 11, "pseudo"),
            ("pseudo_single_dx7", 7, 8, 0, "pseudo"),
        ]
        for addr, name in RIX_FUNCS:
            for cfg_name, dx, c1, c2, pat in configs:
                tc = _make_mc_case(0x10, dx, c1, c2, pat)
                self.assertOracleMatch(addr, tc, label=f"{name}_{cfg_name}", ret_kind="void")

    def test_all_8_ri0_chroma_halfpel_mmi_kernels(self):
        """Test ALL 8 _ri0_000..111 chroma MMI kernels across rounding ties, max, zeros, split/single strips, and dx shifts."""
        configs = [
            ("ties_split_dx3", 3, 5, 3, "rounding_ties"),
            ("max_split_dx0", 0, 4, 4, "max_overflow"),
            ("zeros_single_dx1", 1, 8, 0, "zeros"),
            ("pseudo_split_dx7", 7, 3, 5, "pseudo"),
            ("pseudo_single_dx4", 4, 4, 0, "pseudo"),
        ]
        for addr, name in RI0_FUNCS:
            for cfg_name, dx, c1, c2, pat in configs:
                tc = _make_mc_case(0x08, dx, c1, c2, pat)
                self.assertOracleMatch(addr, tc, label=f"{name}_{cfg_name}", ret_kind="void")

    def test_copy_and_copyadd_ref_image_mmi(self):
        """Test 00103BE8 (_copyAddRefImage) & 00103C48 (_copyRefImage) — both recorded samples & synthetic edge patterns."""
        for addr in ("00103BE8", "00103C48"):
            samples = list_samples(addr)
            self.assertTrue(samples, f"{addr} missing samples")
            for sp in samples[:3]:
                tc = TestCase.from_sample(addr, sp.name)
                self.assertOracleMatch(addr, tc, label=sp.stem, ret_kind="void")
            # Synthetic saturation / rounding boundary test in SPR + RAM
            tc = TestCase.from_sample(addr, samples[0].name)
            a0 = tc.st["gpr"][4] & 0x0FFFFFFF
            a1 = tc.st["gpr"][5] & 0xFFFFFFFF
            a2 = tc.st["gpr"][6] & 0xFFFFFFFF
            # Fill 24*16 = 0x180 bytes of extreme rounding values
            tc.write_bytes(a0, bytes([0xFF, 0xFE, 0x00, 0x01, 0x7F, 0x80, 0x55, 0xAA] * 48))
            tc.write_bytes(a1, bytes([0x01, 0xFF, 0xFF, 0x00, 0x80, 0x7F, 0xAA, 0x55] * 48))
            tc.write_bytes(a2, bytes([0x00, 0xFF, 0x80, 0x7F, 0xFE, 0x01, 0x33, 0xCC] * 48))
            self.assertOracleMatch(addr, tc, label="synthetic_extremes", ret_kind="void")

    def test_mpeg_mv_predict_00104BD0_all_branches(self):
        """Test all branches of 00104BD0 (MPEG motion vector delta decoding + wraparound + half-pel shift)."""
        # Signature: void func_00104BD0(s32 *pmv, s32 r_size, s32 motion_code, s32 residual, s32 full_pel)
        cases = [
            # (label, pmv_init, r_size, motion_code, residual, full_pel, must_reach)
            ("zero_code_full0", 12, 1, 0, 0, 0, (0x00104C18, 0x00104C4C)),
            ("zero_code_full1", 12, 1, 0, 0, 1, (0x00104BE8, 0x00104C4C)),
            ("pos_no_wrap", 4, 2, 3, 1, 0, (0x00104BEC, 0x00104C04)),
            ("pos_wrap_high", 60, 2, 10, 3, 0, (0x00104C0C, 0x00104C14)),
            ("neg_no_wrap", -4, 2, -3, 1, 0, (0x00104C20, 0x00104C3C)),
            ("neg_wrap_low", -60, 2, -10, 3, 0, (0x00104C40, 0x00104C44)),
            ("neg_full_pel", -10, 1, -2, 0, 1, (0x00104BE8, 0x00104C20)),
        ]
        for label, pmv_val, r_size, mcode, resid, fpel, reach in cases:
            tc = TestCase.synthetic(load_vu0=False)
            p_pmv = tc.alloc_bytes(struct.pack("<i", pmv_val), align=16, guard=16)
            tc.set_args(p_pmv, r_size, mcode, resid, fpel)
            self.assertOracleMatch("00104BD0", tc, label=label, ret_kind="void", must_reach=reach)

    def test_mpeg_ipu_sdk_recorded_and_regressions(self):
        """Test naked & inline-asm MPEG/IPU SDK functions + documented regressions (001042B0, 001050A0, 00107CB8)."""
        for addr in (
            "00107168", "001081C8", "00108920", "00108CD8",
            "00101F40", "00103CD0", "001042B0", "001050A0",
            "00107E10", "00108AA0",
        ):
            samples = list_samples(addr)
            self.assertTrue(samples, f"{addr} missing samples")
            for sp in samples[:3]:
                tc = TestCase.from_sample(addr, sp.name)
                self.assertOracleMatch(addr, tc, label=sp.stem, max_insns=2_000_000)

        # 00107CB8 (_sceMpegFlush) regression: passes D_001DB704 (non-zero global), NOT literal 0, to 00107D38!
        for sp in list_samples("00107CB8")[:3]:
            tc = TestCase.from_sample("00107CB8", sp.name)
            self.assertOracleMatch("00107CB8", tc, label=sp.stem)
        # Also test synthetic active flush path where D_001DB704 != 0
        tc_fl = TestCase.synthetic(load_vu0=False)
        mp_ctx = tc_fl.alloc(0x80, align=16, guard=16)
        tc_fl.write_u32(0x001DB704, 0x12345678)
        tc_fl.set_args(mp_ctx)
        self.assertOracleMatch("00107CB8", tc_fl, label="synthetic_active_flush", ret_kind="void")


if __name__ == "__main__":
    unittest.main()
