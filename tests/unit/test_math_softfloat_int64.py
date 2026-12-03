"""Unit & edge-case tests for 64-bit integer math, softfloat double/float, and libm routines.

Targets (ASM / inline-ASM / documented C regressions):
- 0010ACE0 ftoi               (naked, UNSAMPLED! double->int with 0 / 9999 / round-up / shift-left branches)
- 001158C0 isinf_d            (naked, IEEE double +-Inf check vs NaN/finite/subnormal)
- 00115C10 copysignf          (naked, f32 copysign incl. +-0, NaN, Inf)
- 0011A3C0 _ulp               (naked, UNSAMPLED! Newlib dtoa ulp() across all 4 normal/subnormal branches)
- 0011A758 _ratio             (naked, UNSAMPLED! Newlib dtoa Bigint ratio() — previously broke car-select)
- 0011CDE0 __divdi3           (inline-asm multu, 64-bit signed div — all Knuth D & sign/overflow edges)
- 0011D738 __moddi3           (naked, UNSAMPLED! 64-bit signed rem — all Knuth D & sign/overflow edges)
- 0011DDA0 __muldi3           (naked, 64-bit multiply)
- 0011DE00 __udivdi3          (inline-asm multu, 64-bit unsigned div — all 4 shift/norm branches)
- 0011E3D0 __umoddi3          (inline-asm multu, 64-bit unsigned rem — all 4 shift/norm branches)
- 0011E910 __pack_d           (documented C regression: 57->61 bit overflow const)
- 0011EA40 __unpack_d         (naked, fp-bit double unpack: 0/-0/subnormal/normal/Inf/qNaN/sNaN)
- 0011ED78 dpsub              (naked, double subtract: cancellation, ties, Inf, NaN, subnormal)
- 0011F308 dpcmp              (naked, double compare: <, ==, >, +-0, +-Inf, NaN)
- 0011F548 __negdf2           (naked, UNSAMPLED! double negate: +-0, normal, subnormal, Inf, NaN)
- 0011FAA0 fpmul              (inline-asm multu, UNSAMPLED! soft single multiply)
- 00114BD0 __kernel_rem_pio2f (documented C regression: off-by-one fq loop & zero-chop do-while)
- 00119CE8 _i2b               (documented C regression: missing return value)
- 001BE2B0 perf_timer_mul     (inline-asm multu, 64-bit counter wrap + circular buffer)
"""
from __future__ import annotations

import struct
import unittest

from tests.oracle import OracleTestCase, TestCase, f32_bits, f64_bits, list_samples


DOUBLE_SPECIALS = [
    ("pos_zero", 0x0000000000000000),
    ("neg_zero", 0x8000000000000000),
    ("min_subnorm", 0x0000000000000001),
    ("max_subnorm", 0x000FFFFFFFFFFFFF),
    ("neg_subnorm", 0x8000000000000007),
    ("min_normal", 0x0010000000000000),
    ("one", f64_bits(1.0)),
    ("neg_one", f64_bits(-1.0)),
    ("half", f64_bits(0.5)),
    ("pi", f64_bits(3.141592653589793)),
    ("large", f64_bits(1e100)),
    ("max_double", 0x7FEFFFFFFFFFFFFF),
    ("pos_inf", 0x7FF0000000000000),
    ("neg_inf", 0xFFF0000000000000),
    ("qnan", 0x7FF8000000000000),
    ("snan", 0x7FF0000000000001),
    ("neg_qnan", 0xFFF8000000000001),
]


class TestMathSoftfloatInt64(OracleTestCase):
    # ---- 0010ACE0 ftoi (UNSAMPLED naked) ----
    def test_ftoi_all_branches(self):
        """Exercise all 5 branches of 0010ACE0 (ftoi): tiny->0, huge->9999, round-down, round-up ((m&3)==3), shift-left."""
        cases = [
            # (label, double_bits, must_reach)
            ("zero_underflow", f64_bits(0.0), (0x0010ACFC,)),
            ("tiny_underflow", f64_bits(0.25), (0x0010ACFC,)),
            ("huge_overflow_9999", f64_bits(1e30), (0x0010AD0C,)),
            ("inf_overflow_9999", 0x7FF0000000000000, (0x0010AD0C,)),
            ("exact_1", f64_bits(1.0), (0x0010AD44, 0x0010AD64)),
            ("exact_42", f64_bits(42.0), (0x0010AD44, 0x0010AD64)),
            ("round_up_3_quarters", f64_bits(1.75), (0x0010AD4C, 0x0010AD54)),   # (mant & 3) == 3 -> +1!
            ("round_down_half", f64_bits(1.5), (0x0010AD44, 0x0010AD64)),
            ("round_up_99_75", f64_bits(99.75), (0x0010AD4C, 0x0010AD54)),
            ("exp_ge_0_shift_left", f64_bits(float(1 << 53)), (0x0010AD58, 0x0010AD60)),  # exp - 0x433 >= 0
            ("exp_boundary_12", f64_bits(float(1 << 64)), (0x0010AD58,)),                 # exp - 0x433 == 12
            ("exp_boundary_13", f64_bits(float(1 << 65)), (0x0010AD0C,)),                 # exp - 0x433 == 13 -> 9999
        ]
        for label, bits, reach in cases:
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_args64(bits)
            self.assertOracleMatch("0010ACE0", tc, label=label, ret_kind="int", must_reach=reach)

    # ---- 001158C0 isinf(double) ----
    def test_isinf_double_all_specials(self):
        """001158C0 returns 1 ONLY for +Inf and -Inf; 0 for NaN (both qNaN and sNaN!), finite, 0, subnormal."""
        for label, bits in DOUBLE_SPECIALS:
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_args64(bits)
            exp = 1 if label in ("pos_inf", "neg_inf") else 0
            self.assertOracleMatch("001158C0", tc, label=label, ret_kind="int", expect_v0=exp)

    # ---- 00115C10 copysignf ----
    def test_copysignf_edge_cases(self):
        """Bit-exact sign-bit transfer across +-0, normals, subnormals, +-Inf, +-NaN."""
        pairs = [
            ("pos_pos", f32_bits(3.5), f32_bits(1.0), f32_bits(3.5)),
            ("pos_neg", f32_bits(3.5), f32_bits(-1.0), f32_bits(-3.5)),
            ("neg_pos", f32_bits(-3.5), f32_bits(0.0), f32_bits(3.5)),
            ("pzero_nzero", 0x00000000, 0x80000000, 0x80000000),
            ("nzero_pzero", 0x80000000, 0x00000000, 0x00000000),
            ("inf_neg", 0x7F800000, 0x80000000, 0xFF800000),
            ("nan_neg", 0x7FC01234, 0xBF800000, 0xFFC01234),
            ("neg_nan_pos", 0xFFC01234, 0x00000001, 0x7FC01234),
        ]
        for label, m, s, exp in pairs:
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_fargs_bits(m, s)
            self.assertOracleMatch("00115C10", tc, label=label, ret_kind="float", expect_f0_bits=exp)

    # ---- 0011A3C0 _ulp (UNSAMPLED naked) ----
    def test_ulp_all_4_exponent_regimes(self):
        """Exercise all 4 branches of Newlib _ulp (0011A3C0): normal, subnorm-hi, subnorm-lo, min-subnorm."""
        cases = [
            ("normal_1.0", f64_bits(1.0), (0x0011A3DC,)),
            ("normal_neg_1e50", f64_bits(-1e50), (0x0011A3DC,)),
            ("boundary_exp_53", 53 << 52, (0x0011A3DC,)),       # exp - 52 = 1 > 0
            ("boundary_exp_52", 52 << 52, (0x0011A3F4,)),       # exp - 52 = 0 -> subnorm hi (0x00080000)
            ("subnorm_hi_mid", 40 << 52, (0x0011A3F4,)),        # 52 - 40 = 12 < 20
            ("boundary_exp_33", 33 << 52, (0x0011A3F4,)),       # 52 - 33 = 19 < 20
            ("boundary_exp_32", 32 << 52, (0x0011A41C,)),       # 52 - 32 = 20 -> subnorm lo
            ("subnorm_lo_mid", 15 << 52, (0x0011A41C,)),        # shift = 37 -> a0 = 17 < 31
            ("boundary_exp_2", 2 << 52, (0x0011A41C,)),         # shift = 50 -> a0 = 30 < 31
            ("boundary_exp_1", 1 << 52, (0x0011A430,)),         # shift = 51 -> a0 = 31 -> min subnorm 1
            ("zero_min_subnorm", 0, (0x0011A430,)),
        ]
        for label, bits, reach in cases:
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_args64(bits)
            self.assertOracleMatch("0011A3C0", tc, label=label, ret_kind="int64", must_reach=reach)

    # ---- 0011A758 _ratio (UNSAMPLED naked — broke car-select!) ----
    def test_ratio_bigint_both_branches(self):
        """Exercise Newlib _ratio(Bigint *a, Bigint *b) on k>0, k==0, k<0, single & multi-word Bigints."""
        # Newlib Bigint layout: +0x00 next, +0x04 k, +0x08 maxwds, +0x0C sign, +0x10 wds, +0x14 x[wds]
        def make_bigint(tc: TestCase, words: list[int]) -> int:
            raw = struct.pack("<5I", 0, 0, len(words), 0, len(words)) + struct.pack(f"<{len(words)}I", *words)
            return tc.alloc_bytes(raw, align=16, guard=16)

        cases = [
            ("k_gt_0_a_bigger", [0x12345678, 0x0000ABCD], [0x00000005], (0x0011A7B8,)),
            ("k_lt_0_b_bigger", [0x00000007], [0x87654321, 0x0000FEDC], (0x0011A7D8,)),
            ("k_eq_0_equal", [0x80000000], [0x80000000], (0x0011A7D8,)),
            ("multiword_close_k_gt_0", [0xFFFFFFFF, 0x00010000, 0x00000004], [0x00000001, 0x00020000, 0x00000002], (0x0011A7B8,)),
            ("multiword_small_ratio", [0x00000001, 0x00000001], [0xFFFFFFFF, 0x7FFFFFFF, 0x00000010], (0x0011A7D8,)),
        ]
        for label, wa, wb, reach in cases:
            tc = TestCase.synthetic(load_vu0=False)
            pa = make_bigint(tc, wa)
            pb = make_bigint(tc, wb)
            tc.set_args(pa, pb)
            self.assertOracleMatch("0011A758", tc, label=label, ret_kind="int64", must_reach=reach)

    # ---- 0011DDA0 __muldi3 ----
    def test_muldi3_edge_cases(self):
        """64-bit multiplication: zero, one, -1, 32-bit cross-carry, INT64_MIN, UINT64_MAX."""
        pairs = [
            (0, 0), (0, 0x123456789ABCDEF0), (1, 0xFEDCBA9876543210),
            (0xFFFFFFFF, 0xFFFFFFFF), (0x100000000, 0x100000000),
            (0xFFFFFFFFFFFFFFFF, 0xFFFFFFFFFFFFFFFF),
            (0x8000000000000000, 2), (0x8000000000000001, 3),
            (0x0123456789ABCDEF, 0xFEDCBA9876543210),
        ]
        for a, b in pairs:
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_args64(a, b)
            exp = (a * b) & 0xFFFFFFFFFFFFFFFF
            self.assertOracleMatch("0011DDA0", tc, label=f"{a:X}*{b:X}", ret_kind="int64", expect_v0_64=exp)

    # ---- 0011DE00 __udivdi3 & 0011E3D0 __umoddi3 ----
    def test_udivdi3_and_umoddi3_all_paths(self):
        """Exercise all Knuth Algorithm D paths in __udivdi3 and __umoddi3: d1==0, n1<d0, d1!=0 bm==0, d1!=0 bm!=0, add-back."""
        pairs = [
            ("zero_div", 0, 1),
            ("one_div", 1, 1),
            ("small_lt", 5, 10),
            ("small_exact", 100, 10),
            ("d1_0_n1_lt_d0", 0x00000003_12345678, 0x00000000_80000000),
            ("d1_0_n1_ge_d0", 0x12345678_9ABCDEF0, 0x00000000_00010007),
            ("d1_0_pow2", 0xFFFFFFFF_FFFFFFFF, 0x00000000_80000000),
            ("d1_nz_gt", 0x00000001_00000000, 0x00000002_00000000),
            ("d1_nz_eq", 0x80000001_23456789, 0x80000001_23456789),
            ("d1_nz_bm_0", 0xFFFFFFFF_FFFFFFFF, 0x80000000_00000001),       # top bit of d1 set -> bm == 0
            ("d1_nz_bm_0_q0", 0x80000000_00000000, 0x80000000_00000001),    # bm == 0, n < d -> q = 0
            ("d1_nz_bm_nz", 0x7FFFFFFF_FFFFFFFF, 0x00000001_FFFFFFFF),      # bm != 0, triggers q-- add-back!
            ("knuth_addback", 0x00000007_FFFFFFFE, 0x00000001_FFFFFFFF),
            ("max_div_3", 0xFFFFFFFF_FFFFFFFF, 3),
            ("max_div_max", 0xFFFFFFFF_FFFFFFFF, 0xFFFFFFFF_FFFFFFFF),
        ]
        for label, a, b in pairs:
            tc_q = TestCase.synthetic(load_vu0=False)
            tc_q.set_args64(a, b)
            self.assertOracleMatch("0011DE00", tc_q, label=label, ret_kind="int64", expect_v0_64=a // b)

            tc_r = TestCase.synthetic(load_vu0=False)
            tc_r.set_args64(a, b)
            self.assertOracleMatch("0011E3D0", tc_r, label=label, ret_kind="int64", expect_v0_64=a % b)

    # ---- 0011CDE0 __divdi3 & 0011D738 __moddi3 (UNSAMPLED naked!) ----
    def test_divdi3_and_moddi3_all_signs_and_paths(self):
        """Exercise all sign combinations (+/+, +/-, -/+, -/-), INT64_MIN, and all Knuth D paths."""
        M64 = 0xFFFFFFFFFFFFFFFF
        pairs = [
            ("pos_pos", 123456789012345, 98765),
            ("pos_neg", 123456789012345, -98765),
            ("neg_pos", -123456789012345, 98765),
            ("neg_neg", -123456789012345, -98765),
            ("zero_neg", 0, -7),
            ("large_d1_bm_0", 0x7FFFFFFF_FFFFFFFF, 0x40000000_00000001),
            ("large_d1_bm_nz", -0x7FFFFFFF_FFFFFFFF, 0x00000001_FFFFFFFF),
            ("knuth_neg_neg", -0x00000007_FFFFFFFE, -0x00000001_FFFFFFFF),
            ("int64_min_div_2", -(1 << 63), 2),
            ("int64_min_div_neg2", -(1 << 63), -2),
            ("int64_min_div_3", -(1 << 63), 3),
            ("int64_min_div_max", -(1 << 63), (1 << 63) - 1),
            ("int64_max_div_min", (1 << 63) - 1, -(1 << 63)),
        ]
        for label, a, b in pairs:
            # C truncation toward zero semantics
            q = int(abs(a) // abs(b)) * (-1 if (a < 0) ^ (b < 0) else 1)
            r = a - q * b
            tc_q = TestCase.synthetic(load_vu0=False)
            tc_q.set_args64(a & M64, b & M64)
            self.assertOracleMatch("0011CDE0", tc_q, label=label, ret_kind="int64", expect_v0_64=q & M64)

            tc_r = TestCase.synthetic(load_vu0=False)
            tc_r.set_args64(a & M64, b & M64)
            self.assertOracleMatch("0011D738", tc_r, label=label, ret_kind="int64", expect_v0_64=r & M64)

    # ---- 0011EA40 __unpack_d, 0011E910 __pack_d, 0011F548 __negdf2 ----
    def test_softfloat_double_unpack_neg_pack(self):
        """Test __unpack_d, __negdf2 (UNSAMPLED), and __pack_d (57->61 bit overflow regression) on all IEEE double classes."""
        for label, bits in DOUBLE_SPECIALS:
            # __unpack_d(&src, &dst)
            tc_u = TestCase.synthetic(load_vu0=False)
            p_src = tc_u.alloc_bytes(struct.pack("<Q", bits), align=16, guard=16)
            p_dst = tc_u.alloc(0x20, align=16, fill=0xCC, guard=16)
            tc_u.set_args(p_src, p_dst)
            res_u = self.assertOracleMatch("0011EA40", tc_u, label=label, ret_kind="void")

            # Feed unpacked struct directly into __pack_d (0011E910)
            unpacked = res_u.read_bytes(p_dst, 0x20)
            tc_p = TestCase.synthetic(load_vu0=False)
            p_in = tc_p.alloc_bytes(unpacked, align=16, guard=16)
            tc_p.set_args(p_in)
            self.assertOracleMatch("0011E910", tc_p, label=f"roundtrip_{label}", ret_kind="int64")

            # __negdf2(bits)
            tc_n = TestCase.synthetic(load_vu0=False)
            tc_n.set_args64(bits)
            self.assertOracleMatch("0011F548", tc_n, label=label, ret_kind="int64")

        # Specific regression for 0011E910 __pack_d: 61-bit mantissa overflow rounding (2026-11-23 fix!)
        tc_ov = TestCase.synthetic(load_vu0=False)
        # fp_number_type: class=3 (CLASS_NUMBER), sign=0, normal_exp=10, fraction=0x1FFFFFFFFFFFFFFF (bits >= 57..60 set)
        pkt = struct.pack("<3iI Q", 3, 0, 10, 0, 0x1FFFFFFFFFFFFFFF)
        p_ov = tc_ov.alloc_bytes(pkt, align=16, guard=16)
        tc_ov.set_args(p_ov)
        self.assertOracleMatch("0011E910", tc_ov, label="pack_d_overflow_61bit", ret_kind="int64")

    # ---- 0011ED78 dpsub & 0011F308 dpcmp ----
    def test_dpsub_and_dpcmp_edge_cases(self):
        """Test soft-double subtraction and comparison on cancellation, ties, subnormals, +-0, +-Inf, NaN."""
        pairs = [
            ("1_minus_1", f64_bits(1.0), f64_bits(1.0)),
            ("p0_minus_p0", 0x0000000000000000, 0x0000000000000000),
            ("p0_minus_n0", 0x0000000000000000, 0x8000000000000000),
            ("n0_minus_p0", 0x8000000000000000, 0x0000000000000000),
            ("n0_minus_n0", 0x8000000000000000, 0x8000000000000000),
            ("pos_lt", f64_bits(1.25), f64_bits(2.5)),
            ("pos_gt", f64_bits(2.5), f64_bits(1.25)),
            ("neg_neg", f64_bits(-3.5), f64_bits(-1.25)),
            ("tiny_cancel", f64_bits(1.0), f64_bits(1.0 - 2**-52)),
            ("huge_minus_tiny", f64_bits(1e100), f64_bits(1e-100)),
            ("subnorm_sub", 0x0000000000000005, 0x0000000000000003),
            ("inf_minus_inf", 0x7FF0000000000000, 0x7FF0000000000000),
            ("inf_minus_ninf", 0x7FF0000000000000, 0xFFF0000000000000),
            ("nan_left", 0x7FF8000000000000, f64_bits(1.0)),
            ("nan_right", f64_bits(1.0), 0x7FF8000000000000),
            ("nan_both", 0x7FF8000000000000, 0xFFF8000000000001),
        ]
        for label, a, b in pairs:
            tc_s = TestCase.synthetic(load_vu0=False)
            tc_s.set_args64(a, b)
            self.assertOracleMatch("0011ED78", tc_s, label=label, ret_kind="int64")

            tc_c = TestCase.synthetic(load_vu0=False)
            tc_c.set_args64(a, b)
            self.assertOracleMatch("0011F308", tc_c, label=label, ret_kind="int")

    # ---- 0011FAA0 fpmul (UNSAMPLED inline-asm multu; takes f32 in $f12/$f13!) ----
    def test_fpmul_edge_cases(self):
        """Test soft-float single multiply 0011FAA0 across ALL branches: NaN, Inf*0, Inf*norm, 0*norm, hi<0 (even/odd), norm loop, tie-even."""
        pairs = [
            # Normal products covering hi>=0, hi<0 (hi&1==0 and hi&1==1), and while(hi<=0x3FFFFFFF)
            ("pos_pos_norm", f32_bits(1.5), f32_bits(2.25)),
            ("pos_neg_hi_neg_even", f32_bits(1.75), f32_bits(-1.75)),
            ("hi_neg_odd_carry", 0x3FF00001, 0x3FF00001),          # prod hi has bit31=1 & bit0=1
            ("hi_low_norm_loop", 0x3F800000, 0x3F800000),          # 1.0 * 1.0 -> hi=0x40000000
            ("neg_neg", f32_bits(-7.5), f32_bits(-0.125)),
            # Rounding ties: (hi & 0x7F) == 0x40 with hi&0x80!=0, lo!=0, and exact tie-to-even (lo==0)
            ("tie_odd_round_up", 0x3F800003, 0x3F800001),
            ("tie_even_sticky", 0x3F800001, 0x3F800001),
            ("tie_exact_half", 0x3F800001, 0x3FC00000),            # 1.000000119 * 1.5 -> exact midpoint
            # Zero branches (ua zero vs ub zero, sign xor)
            ("pzero_pzero", 0x00000000, 0x00000000),
            ("pzero_nzero", 0x00000000, 0x80000000),
            ("norm_zero", f32_bits(3.5), 0x80000000),              # ub.type == 2 branch
            ("zero_norm", 0x80000000, f32_bits(-3.5)),             # ua.type == 2 branch
            # Subnormals & overflow/underflow
            ("subnorm_norm", 0x00000001, f32_bits(4.0)),
            ("norm_subnorm", f32_bits(4.0), 0x00000003),
            ("underflow_subnorm", 0x00800000, f32_bits(0.25)),
            ("overflow_inf", 0x7F7FFFFF, f32_bits(2.0)),
            # Inf branches (ua Inf * 0, ub Inf * 0, ua Inf * norm, ub Inf * norm)
            ("ua_inf_ub_zero_nan", 0x7F800000, 0x00000000),
            ("ua_zero_ub_inf_nan", 0x00000000, 0xFF800000),
            ("ua_inf_norm", 0x7F800000, f32_bits(-1.0)),
            ("norm_ub_inf", f32_bits(-2.0), 0x7F800000),
            # NaN branches (ua NaN vs ub NaN)
            ("ua_qnan", 0x7FC00001, f32_bits(1.0)),
            ("ub_qnan", f32_bits(1.0), 0xFFC00002),
        ]
        for label, a, b in pairs:
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_fargs_bits(a, b)
            self.assertOracleMatch("0011FAA0", tc, label=label, ret_kind="float")

    # ---- Documented C regressions: 00114BD0, 00119CE8, 001BE2B0 ----
    def test_rem_pio2f_i2b_and_perf_timer_regressions(self):
        """Verify 00114BD0 (__kernel_rem_pio2f), 00119CE8 (_i2b return value), and 001BE2B0 (multu timer)."""
        for sp in list_samples("00114BD0")[:3]:
            tc = TestCase.from_sample("00114BD0", sp.name)
            self.assertOracleMatch("00114BD0", tc, label=sp.stem)

        for sp in list_samples("00119CE8")[:3]:
            tc = TestCase.from_sample("00119CE8", sp.name)
            self.assertOracleMatch("00119CE8", tc, label=sp.stem, ret_kind="int")

        for sp in list_samples("001BE2B0")[:3]:
            tc = TestCase.from_sample("001BE2B0", sp.name)
            self.assertOracleMatch("001BE2B0", tc, label=sp.stem)
            # Test circular buffer wraparound at index 15 -> 0
            tc_wrap = TestCase.from_sample("001BE2B0", sp.name)
            tc_wrap.write_u32(0x001F16F0 + 0x33E4, 15)
            self.assertOracleMatch("001BE2B0", tc_wrap, label=f"{sp.stem}_wrap15")


if __name__ == "__main__":
    unittest.main()
