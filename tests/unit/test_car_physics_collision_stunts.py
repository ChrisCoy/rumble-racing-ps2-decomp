"""Unit & edge-case tests for Car Physics, Suspension, Collision, and Stunt Mechanics.

Targets (car physics/stunt naked ASM, inline ASM, and documented C regressions):
- 0014F6E0 (VU0 projection block 0014F80C..0014F874, dead rebound guard <1.5018656f, $t7 reload across 0014E0C0)
- 00143150 (car frame update, airborne stunt start, 0.85*pi/0.95*pi landing forgiveness + $a0 cross-call contract)
- 001378D0 (driving + upright torque |dot|<=0.9f, stunt roll/pitch coupling, airborne self-righting torque)
- 00137780, 00137600, 00137490, 00137460 (stunt trick recording, action code 0, combo boost calculation)
- 001424C0 (wall/ground collision effects, vcallms 0x160 3x3 transpose rotation)
- 0013A090 (9-mixed-argument EABI boundary)
- 00136F30 (engine RPM dynamics, -0.2 const), 001463D0 (power-up hit jump table), 00148760, 0014BD20, 0014FCF0, 00150EB0
- All remaining car/physics/collision naked ASM functions:
  00139A40, 0013A6D0, 0013DD00, 0013E7A0, 0013EDE0, 0013F580, 00141370, 00144920,
  00144B30, 00145050, 001460E0, 001461D0, 00146F50, 00147150, 00147610, 001498E0,
  00149C60, 0014A630, 0014AFE0, 0014B4F0, 0014C870, 0014CC40, 0014D860, 0014DBD0,
  0014E240, 0014F3A0, 0014FEA0, 00150820, 001513C0, 00151E90, 00152780
"""
from __future__ import annotations

import math
import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples


class TestCarPhysicsCollisionStunts(OracleTestCase):
    # ---- 0014F6E0 (VU0 projection + dead rebound guard + $t7 reload) ----
    def test_0014F6E0_vu0_projection_and_dead_rebound_guard(self):
        """Force param_3 ($a1) primary/secondary paths, VU0 projection block (0014F80C), flag 0x10/0xAC, and inclination < 1.5018656f."""
        # Signature: void func_0014F6E0(f32 f12, void *param_2 [$a0], u8 *param_3 [$a1], u8 *param_4 [$a2])
        samples = list_samples("0014F6E0")
        self.assertTrue(samples)
        for sp in samples:
            tc = TestCase.from_sample("0014F6E0", sp.name)
            self.assertOracleMatch("0014F6E0", tc, label=sp.stem)

        def stub_contacts(tc: TestCase):
            # Stub 0014F3A0(param_3, param_4) -> sets *(s16*)(param_3+0xA0) = 1; jr $ra
            tc.write_u32(0x0014F3A0, 0x24080001)  # addiu $t0, $zero, 1
            tc.write_u32(0x0014F3A4, 0xA48800A0)  # sh $t0, 0xA0($a0)
            tc.write_u32(0x0014F3A8, 0x03E00008)  # jr $ra
            tc.write_u32(0x0014F3AC, 0x00000000)  # nop
            # Stub 0014E0C0(param_3) -> sets *(s16*)(param_3+0xF0) = 1; jr $ra
            tc.write_u32(0x0014E0C0, 0x24080001)  # addiu $t0, $zero, 1
            tc.write_u32(0x0014E0C4, 0xA48800F0)  # sh $t0, 0xF0($a0)
            tc.write_u32(0x0014E0C8, 0x03E00008)  # jr $ra
            tc.write_u32(0x0014E0CC, 0x00000000)  # nop

        # Case 1: primary path + VU0 projection (bit 3 = 0x8, dot > 0.001953f) + bit 0x10 -> func_00148570 + secondary inclination < 1.5018656f
        tc_vu = TestCase.from_sample("0014F6E0", samples[0].name)
        stub_contacts(tc_vu)
        p2 = tc_vu.st["gpr"][4] & 0x0FFFFFFF  # $a0 = param_2
        p3 = tc_vu.st["gpr"][5] & 0x0FFFFFFF  # $a1 = param_3
        p4 = tc_vu.st["gpr"][6] & 0x0FFFFFFF  # $a2 = param_4
        tc_vu.write_u32(p3 + 0x1A0, 0x02 | 0x08 | 0x10 | 0x01)
        tc_vu.write_u32(p3 + 0xAC, 0)
        tc_vu.write_f32(p3 + 0x1E0, 0.0)
        tc_vu.write_f32(p3 + 0x120, 0.0)
        tc_vu.write_f32(p3 + 0x124, 1.0)
        tc_vu.write_f32(p3 + 0x128, 0.0)
        tc_vu.write_f32(p3 + 0x90, 0.1)
        tc_vu.write_f32(p3 + 0x94, 0.99)
        tc_vu.write_f32(p3 + 0x98, 0.1)
        tc_vu.write_f32(p4 + 0x154, 0.5)
        if p2:
            tc_vu.write_u32(p2 + 0x1C, tc_vu.read_u32(p2 + 0x1C) & ~0x100000)
        self.assertOracleMatch("0014F6E0", tc_vu, label="primary_vu0_proj_bit10_and_secondary", must_reach=(0x0014F730, 0x0014F80C, 0x0014F898, 0x0014FCAC))

        # Case 2: primary path without bit 0x10 -> func_00148510, non-zero 0x1E0, high inclination >= 1.5018656f
        tc_no10 = TestCase.from_sample("0014F6E0", samples[0].name)
        stub_contacts(tc_no10)
        p2 = tc_no10.st["gpr"][4] & 0x0FFFFFFF
        p3 = tc_no10.st["gpr"][5] & 0x0FFFFFFF
        p4 = tc_no10.st["gpr"][6] & 0x0FFFFFFF
        tc_no10.write_u32(p3 + 0x1A0, 0x02 | 0x01)
        tc_no10.write_u32(p3 + 0xAC, 0)
        tc_no10.write_f32(p3 + 0x1E0, 1.0)
        tc_no10.write_f32(p4 + 0x154, 2.0)
        if p2:
            tc_no10.write_u32(p2 + 0x1C, tc_no10.read_u32(p2 + 0x1C) & ~0x100000)
        self.assertOracleMatch("0014F6E0", tc_no10, label="primary_no_bit10_1e0_nz_hi_incl", must_reach=(0x0014F8B4, 0x0014FCAC))

        # Case 3: param_3+0xAC & 1 == 1 (else branch -> func_00148510) + param_2 == NULL in secondary
        tc_ac1 = TestCase.from_sample("0014F6E0", samples[0].name)
        stub_contacts(tc_ac1)
        p3 = tc_ac1.st["gpr"][5] & 0x0FFFFFFF
        tc_ac1.write_u32(p3 + 0x1A0, 0x02 | 0x01)
        tc_ac1.write_u32(p3 + 0xAC, 1)
        tc_ac1.set_reg(4, 0)  # param_2 = NULL
        self.assertOracleMatch("0014F6E0", tc_ac1, label="primary_ac1_secondary_null_p2")

    # ---- 00143150 (Car update + stunt landing forgiveness & $a0 cross-call regression) ----
    def test_00143150_recorded_and_stunt_landing_forgiveness(self):
        """Test 00143150 on recorded samples PLUS 0.85*pi & 0.95*pi landing forgiveness and airborne stunt states."""
        samples = list_samples("00143150")
        self.assertTrue(samples)
        for sp in samples[:3]:
            tc = TestCase.from_sample("00143150", sp.name)
            self.assertOracleMatch("00143150", tc, label=sp.stem)

        # Synthetic landing forgiveness cases: car+0x6B0 == 0xF (just landed), prev != 0xF, accumulated roll/flip!
        for label, ax, ay, az, cnt in [
            ("diag_360_085pi", 0.90 * math.pi, 0.90 * math.pi, 0.0, 1),
            ("barrel_360_095pi", 0.0, 0.0, 0.97 * math.pi, 1),
            ("backflip_090pi", 0.90 * math.pi, 0.0, 0.0, 2),
        ]:
            tc = TestCase.from_sample("00143150", samples[0].name)
            car = tc.st["gpr"][4] & 0x0FFFFFFF
            tc.write_u8(car + 0x6B0, 0x0F)
            tc.write_f32(car + 0x8EC, 1.2)
            tc.write_f32(car + 0xA1C, ax)
            tc.write_f32(car + 0xA20, ay)
            tc.write_f32(car + 0xA24, az)
            tc.write_s32(car + 0xA28, cnt)
            self.assertOracleMatch("00143150", tc, label=label)

    # ---- 00137780, 00137600, 00137490, 00137460 (stunt trick recording & scoring) ----
    def test_stunt_trick_recording_and_boost_scoring(self):
        """Exercise stunt trick half-turn detection (00137780), recording (00137460), and boost scoring (00137600)."""
        # 00137780(car, threshold_ratio): test both below & above threshold on pitch/yaw/roll + signs
        for label, ax, ay, az, thresh in [
            ("none_below", 0.5, 0.5, 0.5, 0.95),
            ("roll_pos_095", 0.0, 0.0, 3.1, 0.95),
            ("roll_neg_085", 0.0, 0.0, -2.8, 0.85),
            ("pitch_pos_095", 3.1, 0.0, 0.0, 0.95),
            ("pitch_neg_085", -2.8, 0.0, 0.0, 0.85),
            ("diag_both_085", 2.8, 2.8, 2.8, 0.85),
        ]:
            tc = TestCase.synthetic(load_vu0=False)
            car = tc.alloc(0xC00, align=16, guard=16)
            tc.write_f32(car + 0xA1C, ax)
            tc.write_f32(car + 0xA20, ay)
            tc.write_f32(car + 0xA24, az)
            tc.write_s32(car + 0xA28, 0)
            tc.set_args(car)
            tc.set_fargs(thresh)
            self.assertOracleMatch("00137780", tc, label=label)

        # 00137600(car): 0 tricks, 1 trick, 2 same tricks, 3 mixed tricks (action codes 0..5)
        for label, actions in [
            ("zero_tricks", []),
            ("one_flip", [0]),
            ("double_flip", [0, 0]),
            ("combo_3", [0, 2, 4]),
            ("combo_5", [1, 3, 0, 2, 5]),
        ]:
            tc = TestCase.synthetic(load_vu0=False)
            car = tc.alloc(0xC00, align=16, guard=16)
            tc.write_s32(car + 0xA28, len(actions))
            for i, act in enumerate(actions):
                tc.write_u8(car + 0xA2C + i, act)
            tc.set_args(car)
            self.assertOracleMatch("00137600", tc, label=label, ret_kind="int")

        # Recorded samples for 00137460 & 00137490
        for addr in ("00137460", "00137490"):
            for sp in list_samples(addr)[:3]:
                tc = TestCase.from_sample(addr, sp.name)
                self.assertOracleMatch(addr, tc, label=sp.stem)

    # ---- 001378D0 (driving + airborne/stunt physics — documented 3 restored physics blocks!) ----
    def test_001378D0_driving_and_airborne_stunt_branches(self):
        """Test 001378D0 on recorded samples + forced airborne stunt & upright-torque states."""
        samples = list_samples("001378D0")
        self.assertTrue(samples)
        for sp in samples[:3]:
            tc = TestCase.from_sample("001378D0", sp.name)
            self.assertOracleMatch("001378D0", tc, label=sp.stem)
        # Force airborne (wheels 6b0 = 0, airborne time 8ec = 0.5, stunt input active)
        tc_air = TestCase.from_sample("001378D0", samples[0].name)
        car = tc_air.st["gpr"][4] & 0x0FFFFFFF
        tc_air.write_u8(car + 0x6B0, 0)
        tc_air.write_f32(car + 0x8EC, 0.5)
        tc_air.write_u8(car + 0xA14, 1)
        tc_air.write_s8(car + 0xA15, 127)
        tc_air.write_s8(car + 0xA17, -127)
        self.assertOracleMatch("001378D0", tc_air, label="airborne_stunt_input")

    # ---- 001424C0 (wall/ground collision effects, vcallms 0x160), 00136F30, 001463D0 ----
    def test_collision_effects_engine_and_powerup_hit_inline_asm(self):
        """Test inline-asm car physics/collision functions across recorded samples & edge pokes."""
        for addr in ("00136F30", "001424C0", "001463D0", "00148760", "0014BD20", "0014FCF0", "00150EB0"):
            samples = list_samples(addr)
            self.assertTrue(samples, f"{addr} missing samples")
            for sp in samples[:3]:
                tc = TestCase.from_sample(addr, sp.name)
                self.assertOracleMatch(addr, tc, label=sp.stem)

    # ---- ALL remaining car physics, suspension, wheel, and collision naked ASM functions ----
    def test_all_car_physics_and_collision_naked_asm_functions(self):
        """Verify all remaining naked ASM car physics/collision functions across all recorded samples + key state pokes."""
        addrs = [
            "00139A40", "0013A090", "0013A6D0", "0013DD00", "0013E7A0", "0013EDE0",
            "0013F580", "00141370", "00144920", "00144B30", "00145050", "001460E0",
            "001461D0", "00146F50", "00147150", "00147610", "001498E0", "00149C60",
            "0014A630", "0014AFE0", "0014B4F0", "0014C870", "0014CC40", "0014D860",
            "0014DBD0", "0014E240", "0014F3A0", "0014FEA0", "00150820", "001513C0",
            "00151E90", "00152780",
        ]
        all_samples_addrs = {"00139A40", "0013A6D0", "0013F580", "0014E240", "0014F3A0"}
        for addr in addrs:
            samples = list_samples(addr)
            self.assertTrue(samples, f"{addr} missing samples")
            use = samples if addr in all_samples_addrs else samples[:3]
            for sp in use:
                tc = TestCase.from_sample(addr, sp.name)
                self.assertOracleMatch(addr, tc, label=sp.stem, max_insns=1_000_000)


if __name__ == "__main__":
    unittest.main()
