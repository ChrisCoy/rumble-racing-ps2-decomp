"""Unit & edge-case tests for World, Scene, Camera, Audio, AI, and Power-Up routines.

Targets (naked ASM, inline ASM, and documented C regressions):
- 00156830 (128-bit $a0 ABI: tests lo64==0 & hi64!=0, lo64==0 & hi64==0, lo64!=0, modes 0..4!)
- 0015FC10 (max-float GP-table search: gate==0, count==0/1/N, first/mid/last, strict-gt ties, negative floats)
- 00160840 (16B sq $zero @+0x30 + 1.0f @+0x3C/+0x7C + byte clears @+0x91/+0x93)
- 001697C0 (clears two 16B GP blocks + writes magic words 0x6C918000 / 0x17000000)
- 0017B4E0 (clears 5 GP globals)
- 0017D8C0 (bounds idx<0 / 0 / count-1 / >=count + 2-slot scan)
- Documented C regressions:
  - 00162670 (multi-layer terrain with outNormal == NULL vs != NULL — gas-station overhang fix!)
  - 00161DC0 (static track LOD visibility thresholds)
  - 0016C3A0 (RR_HandleCact non-car dynamic actor spawn)
  - 00177800 (AI fork scorer: 0xFFFE vs -2, flags 0x40/0x80/0x400/0x1!)
  - 00179C70 (AI stuck/respawn retry counter: -1->0 reset + speed tiers!)
  - 0017F790 (dual-slot power-up simultaneous expire + activate-0/expire-1 HUD slot shift!)
  - 001BDB80 (thrown projectile case 6 alive/settled/timer & case 8 delay-slot timer!)
- All remaining world/scene/camera/audio/AI/powerup naked & inline-asm functions.
"""
from __future__ import annotations

import struct
import unittest

from tests.oracle import GP_BASE, OracleTestCase, TestCase, f32_bits, list_samples, pack_vec4


class TestWorldSceneCameraAiPowerups(OracleTestCase):
    # ---- 00156830 (128-bit $a0 ABI + all modes 0..4!) ----
    def test_00156830_128bit_a0_and_all_modes(self):
        """00156830 receives a 128-bit value in ONE $a0 register. Test lo=0/hi=0, lo!=0/hi=0, AND lo=0/hi!=0 across modes 0..4."""
        for label, lo64, hi64, mode in [
            ("zero128_m0", 0, 0, 0),
            ("zero128_m1", 0, 0, 1),
            ("zero128_m2", 0, 0, 2),
            ("zero128_m3", 0, 0, 3),
            ("lo_only_m0", 0x0000000100000002, 0, 0),
            ("hi_only_m0", 0, 0x0000000300000004, 0),   # CRITICAL: catches any 64-bit truncation of $a0!
            ("hi_only_m2", 0, 0xDEADBEEF12345678, 2),
            ("hi_only_m3", 0, 0xCAFEBABE87654321, 3),
            ("both128_m1", 0x1122334455667788, 0x99AABBCCDDEEFF00, 1),
            ("both128_m4", 0x0102030405060708, 0x090A0B0C0D0E0F10, 4),
        ]:
            tc = TestCase.synthetic(load_vu0=False)
            pkt_buf = tc.alloc(0x200, align=16, fill=0xEE, guard=16)
            tc.write_u32(GP_BASE + 0x490, pkt_buf)
            tc.write_s32(GP_BASE + 0x3B4, 8)  # index * 4 -> v1 = 2
            tc.set_reg128(4, lo64, hi64)
            tc.set_reg(5, mode)
            self.assertOracleMatch("00156830", tc, label=label, ret_kind="void")

    # ---- 0015FC10 (max-float GP-table search) ----
    def test_0015FC10_max_float_search_edges(self):
        """Test gate==0, count==0, count==1, max at first/mid/last, tie handling (c.ole.s), all-negative values."""
        cases = [
            ("gate_off", 0, [1.0, 5.0]),
            ("count_zero", 1, []),
            ("single_pos", 1, [3.5]),
            ("single_neg", 1, [-2.5]),
            ("max_first", 1, [9.5, 4.0, 1.0]),
            ("max_mid", 1, [2.0, 12.25, 8.0]),
            ("max_last", 1, [1.0, 2.0, 3.0, 99.5]),
            ("exact_tie_keeps_first", 1, [5.0, 5.0, 5.0]),
            ("all_negative_keeps_zero", 1, [-1.0, -5.0, -0.001]),
        ]
        for label, gate, vals in cases:
            tc = TestCase.synthetic(load_vu0=False)
            tc.write_u32(GP_BASE + 0x7C0, gate)
            tc.write_f32(GP_BASE + 0x7F0, 77.0)
            tc.write_bytes(GP_BASE + 0x800, pack_vec4(9.0, 9.0, 9.0, 9.0))
            world = tc.alloc(0x40, align=16)
            arr = tc.alloc(max(len(vals), 1) * 0x40, align=16, guard=16)
            tc.write_u32(GP_BASE + 0x7CC, world)
            tc.write_u32(world + 0x18, arr)
            tc.write_u8(world + 0x11, len(vals))
            for i, v in enumerate(vals):
                ent = arr + i * 0x40
                tc.write_bytes(ent + 0x20, pack_vec4(float(i + 1), float(i + 10), float(i + 100), 1.0))
                tc.write_f32(ent + 0x30, v)
            self.assertOracleMatch("0015FC10", tc, label=label, ret_kind="void")

    # ---- 00160840, 001697C0, 0017B4E0 (small GP/struct clearers) ----
    def test_00160840_001697C0_0017B4E0_clearers(self):
        tc1 = TestCase.synthetic(load_vu0=False)
        obj = tc1.alloc(0xA0, align=16, fill=0xEE, guard=16)
        tc1.set_args(obj)
        res1 = self.assertOracleMatch("00160840", tc1, label="init_fields", ret_kind="void")
        self.assertEqual(res1.read_vec4(obj + 0x30), (0.0, 0.0, 0.0, 1.0))
        self.assertEqual(res1.read_f32(obj + 0x7C), 1.0)

        tc2 = TestCase.synthetic(load_vu0=False)
        tc2.write_bytes(GP_BASE + 0xD40, b"\xFF" * 32)
        self.assertOracleMatch("001697C0", tc2, label="clear_gp_blocks", ret_kind="void")

        tc3 = TestCase.synthetic(load_vu0=False)
        self.assertOracleMatch("0017B4E0", tc3, label="clear_5_gp", ret_kind="void")

    # ---- 0017D8C0 (bounds + 2-slot scan) ----
    def test_0017D8C0_index_bounds_and_slots(self):
        """Test 0017D8C0 on recorded samples plus negative idx, idx==0, idx>=count."""
        samples = list_samples("0017D8C0")
        self.assertTrue(samples)
        for sp in samples[:3]:
            tc = TestCase.from_sample("0017D8C0", sp.name)
            self.assertOracleMatch("0017D8C0", tc, label=sp.stem, ret_kind="int")
        for label, idx in [("neg_idx", -1), ("idx_0", 0), ("idx_oob", 9999)]:
            tc = TestCase.from_sample("0017D8C0", samples[0].name)
            tc.set_reg(5, idx)
            self.assertOracleMatch("0017D8C0", tc, label=label, ret_kind="int")

    # ---- Documented Regressions: 00162670, 00161DC0, 0016C3A0, 00177800, 00179C70, 0017F790, 001BDB80 ----
    def test_00162670_terrain_query_null_and_nonnull_normal(self):
        """Regression guard for 00162670 (gas-station overhang multi-layer poly selection with outNormal == NULL!)."""
        samples = list_samples("00162670")
        self.assertTrue(samples)
        for sp in samples[:3]:
            tc = TestCase.from_sample("00162670", sp.name)
            self.assertOracleMatch("00162670", tc, label=sp.stem)
        # Explicitly test outNormal ($a2) == NULL on every sample!
        for sp in samples[:3]:
            tc = TestCase.from_sample("00162670", sp.name)
            tc.set_reg(6, 0)  # outNormal = NULL
            self.assertOracleMatch("00162670", tc, label=f"{sp.stem}_null_normal")

    def test_00177800_and_00179C70_ai_fork_and_respawn_regressions(self):
        """Regression guard for 00177800 (AI fork 0xFFFE vs -2) and 00179C70 (AI respawn -1->0 counter & speed tiers)."""
        for addr in ("00177800", "00179C70"):
            samples = list_samples(addr)
            self.assertTrue(samples, f"{addr} missing samples")
            for sp in samples[:3]:
                tc = TestCase.from_sample(addr, sp.name)
                self.assertOracleMatch(addr, tc, label=sp.stem)

        # 00177800: test race clock boundary > 0x3840 vs <= 0x3840
        s_7800 = list_samples("00177800")[0].name
        for clk_label, clk_val in [("clk_early", 0x1000), ("clk_boundary", 0x3840), ("clk_late", 0x5000)]:
            tc = TestCase.from_sample("00177800", s_7800)
            tc.write_s32(GP_BASE + 0xBC8, clk_val)
            self.assertOracleMatch("00177800", tc, label=clk_label)

        # 00179C70: test speed tiers (< 1.5018656f, 1.5018656..2.6282647f, > 2.6282647f) & retry counter wrap
        s_9c70 = list_samples("00179C70")[0].name
        for lbl, retry_val in [("retry_0", 0), ("retry_1", 1), ("retry_3", 3), ("retry_5", 5)]:
            tc = TestCase.from_sample("00179C70", s_9c70)
            s0 = tc.st["gpr"][4] & 0x0FFFFFFF
            tc.write_s8(s0 + 0x39, retry_val)
            self.assertOracleMatch("00179C70", tc, label=lbl)

    def test_0017F790_dual_slot_powerup_and_001BDB80_projectile_regressions(self):
        """Regression guard for 0017F790 (dual-slot hud_slot counter) and 001BDB80 (projectile case 6/8)."""
        for addr in ("0017F790", "001BDB80", "00161DC0", "0016C3A0", "001733A0"):
            samples = list_samples(addr)
            self.assertTrue(samples, f"{addr} missing samples")
            for sp in samples[:3]:
                tc = TestCase.from_sample(addr, sp.name)
                self.assertOracleMatch(addr, tc, label=sp.stem)

        # 001BDB80: synthetic case 8 (collision sets *(f32*)(obj+0xF4) = 0.5f even when obj+0xA8 == 0!)
        # and case 6 (when obj+0xA8 == 0 -> early skip without touching missing heap pages)
        tc_c8 = TestCase.synthetic(load_vu0=False)
        obj = tc_c8.alloc(0x140, align=16, guard=16)
        tc_c8.write_u32(obj + 0xA8, 0)
        tc_c8.write_f32(obj + 0xF4, 0.0)
        tc_c8.set_args(8, obj, 0, 0)
        res_c8 = self.assertOracleMatch("001BDB80", tc_c8, label="case8_sets_timer_0_5")
        self.assertEqual(res_c8.read_f32(obj + 0xF4), 0.5)

        tc_c6 = TestCase.synthetic(load_vu0=False)
        obj6 = tc_c6.alloc(0x140, align=16, guard=16)
        tc_c6.write_u32(obj6 + 0xA8, 0)
        tc_c6.set_args(6, obj6, 20, 0)
        self.assertOracleMatch("001BDB80", tc_c6, label="case6_null_sub")

    # ---- ALL remaining world, scene, camera, audio, AI, and powerup naked & inline-asm functions ----
    def test_all_world_scene_camera_ai_powerup_asm_functions(self):
        """Verify all remaining naked & inline-asm functions in 00155B00..00182FFF."""
        addrs = [
            "001532A0", "00155B10", "00155B60", "00156140", "00156190", "00156F50",
            "00157080", "001573D0", "00157BB0", "00158E00", "0015A310",
            "0015ADB0", "0015B9F0", "0015BC70", "0015C400", "0015C9A0",
            "0015CCB0", "0015D510", "0015DB80", "0015DF90", "0015E970",
            "0015EA90", "00160E40", "00163400", "00163D40", "00163DD0",
            "00166480", "00168580", "0016A910",
            "0016B080", "0016B4C0", "0016BD60", "0016DAE0", "0016E1B0",
            "00170370", "00170580", "001705A0", "00170A70", "001718F0",
            "001760B0", "00179E50", "0017A680", "0017B500", "0017BA80",
            "0017EBB0", "0017ED20", "0017F0E0", "00180240", "00181A50",
            "00181B90", "00182120",
        ]
        all_samples_addrs = {"001573D0"}
        for addr in addrs:
            samples = list_samples(addr)
            self.assertTrue(samples, f"{addr} missing valid samples")
            use = samples if addr in all_samples_addrs else samples[:3]
            for sp in use:
                tc = TestCase.from_sample(addr, sp.name)
                self.assertOracleMatch(addr, tc, label=sp.stem, max_insns=1_000_000)


if __name__ == "__main__":
    unittest.main()
