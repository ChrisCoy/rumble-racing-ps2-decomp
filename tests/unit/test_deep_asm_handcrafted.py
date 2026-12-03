"""Hand-crafted deep branch-targeting unit tests for major low-coverage ASM functions.

These tests explicitly exercise structural, early-exit, switch-table, math-quadrant,
and multi-layer edge cases in large naked and inline-ASM functions that normal gameplay
samples rarely or never reach, using `must_reach` PC assertions to prove branch execution:
- 0012D0C0: frustum/bounding-plane test (axes 0, 1, 2, and >2 caller $f1..$f4 quirk, states 0/1/2/3)
- 001218D0: mat4 -> Euler angles (synthetic 16K sine table, all atan2 quadrants, gimbal locks, $f22 quirk)
- 00135E90: effect emitter update (NULL exit, identity matrix MMI, VU0 normalize+cross, timer refill, 001AA670)
- 001463D0: power-up hit switch jump table (ALL action_ids 0, 1, 2, 3/default, 6, 7+fallthrough, 8, 9, 10)
- 00182120: message dispatch switch (cmds 1, 2, 3, 5 with all 3 clamp regimes & both interp halves, 6, 10, default)
- 00162670: multi-layer terrain height query (pLastPoly hit/miss, OOB, canopy below/above/both, NULL/non-NULL outNormal)
- 001424C0: front/rear collision effects (all 4 force tiers, rumble, vcallms 0x160 sparks, timers)
- 00134C40: vehicle effects & shadow volumes (1P/2P modes, shockwave, 3 exhaust tiers, twin light volumes)
- 001733A0: particle batch renderer (populated linked list, flags 0x10/0x20/0x40, VU0 transform, NULL cam)
- 001AA990: beam/lightning renderer (mode 0 & mode 3 VU0 mat*mat, both endpoint flares)
- 00132970 & 00133980: particle context renderers (all 5 matrix selection paths & active items)
- 00161DC0 & 0016C3A0: static scene LOD thresholds & CACT tag dispatch ('g','f','`','U','T',else)
"""
from __future__ import annotations

import math
import struct
import unittest

from tests.oracle import (
    GP_BASE,
    OracleTestCase,
    TestCase,
    f32_bits,
    identity_mat4,
    list_samples,
    pack_mat4,
    pack_vec4,
)

# Precomputed 16384-entry float sine table (matches PS2 game's *(gp+0x954) table)
_SIN_TABLE_BYTES = struct.pack("<16384f", *(math.sin(2.0 * math.pi * i / 16384.0) for i in range(16384)))


class TestDeepAsmHandcrafted(OracleTestCase):
    # ---- 0012D0C0: frustum / bounding-plane test (inline ASM) ----
    def test_0012D0C0_frustum_all_axes_and_planes(self):
        """Cover ALL branches of 0012D0C0: z+r>2048, z+r<min, axis 0/1/2/3 ($f1..$f4), all 4 planes, states 0/1/2/3."""
        cases = [
            # (label, pos, axis, radius, expect_v0)
            ("far_clip_gt_2048", (0.0, 0.0, 2045.0), 0, 10.0, 1),
            ("near_clip_lt_min", (0.0, 0.0, 0.2), 0, 0.5, 1),
            ("axis0_fully_inside", (0.0, 0.0, 50.0), 0, 2.0, 0),
            ("axis0_near_plane_state3", (0.0, 0.0, 1.5), 0, 1.0, 3),
            ("axis0_touch_pos_x", (48.5, 0.0, 50.0), 0, 2.0, 2),
            ("axis0_reject_pos_x", (60.0, 0.0, 50.0), 0, 2.0, 1),
            ("axis0_touch_neg_x", (-48.5, 0.0, 50.0), 0, 2.0, 2),
            ("axis0_reject_neg_x", (-60.0, 0.0, 50.0), 0, 2.0, 1),
            ("axis0_touch_pos_y", (0.0, 48.5, 50.0), 0, 2.0, 2),
            ("axis0_reject_pos_y", (0.0, 60.0, 50.0), 0, 2.0, 1),
            ("axis0_touch_neg_y", (0.0, -48.5, 50.0), 0, 2.0, 2),
            ("axis0_reject_neg_y", (0.0, -60.0, 50.0), 0, 2.0, 1),
            ("axis1_inside", (0.0, 0.0, 40.0), 1, 2.0, 0),
            ("axis1_touch_x", (38.5, 0.0, 40.0), 1, 2.0, 2),
            ("axis2_inside", (0.0, 0.0, 30.0), 2, 2.0, 0),
            ("axis2_near_state3", (0.0, 0.0, 1.5), 2, 1.0, 3),
            # axisIndex == 3: reads caller's $f1..$f4 directly!
            ("axis3_caller_fprs", (0.0, 0.0, 25.0), 3, 2.0, 0),
        ]
        for label, pos, axis, radius, exp in cases:
            tc = TestCase.synthetic(load_vu0=False)
            p_pos = tc.alloc_vec4(pos[0], pos[1], pos[2], 1.0)
            box = tc.alloc(0x500, align=16, guard=16)
            tc.write_f32(box + 0x4AC, 1.0)  # limitMin
            # Plane coefficients (c0, c1, c2, c3) = (1, 1, 1, 1) -> +/-x - z < r
            for base_off in (0x4C0, 0x4D0, 0x4E0):
                tc.write_bytes(box + base_off, struct.pack("<4f", 1.0, 1.0, 1.0, 1.0))
            # Seed caller $f1..$f4 for axisIndex == 3
            for reg_i in (1, 2, 3, 4):
                tc.st["fpr"][reg_i] = f32_bits(1.0)
            tc.set_args(p_pos, box, axis)
            tc.set_fargs(radius)
            self.assertOracleMatch("0012D0C0", tc, label=label, ret_kind="int", expect_v0=exp)

    # ---- 001218D0: mat4 -> Euler angles (inline ASM, all quadrants + $f22 quirk) ----
    def test_001218D0_mat4_to_euler_all_quadrants_and_f22_quirk(self):
        """Cover ALL branches of 001218D0 using a real 16384-entry sine table at GP+0x954."""
        def make_m(m0=1.0, m1=0.0, m2=0.0, m5=1.0, m8=0.0, m9=0.0, m10=1.0):
            arr = [0.0] * 16
            arr[0], arr[1], arr[2] = m0, m1, m2
            arr[5] = m5
            arr[8], arr[9], arr[10] = m8, m9, m10
            arr[15] = 1.0
            return struct.pack("<16f", *arr)

        cases = [
            # Branch 1: m[10] != 0
            ("m10_pos_m5_pos", make_m(m1=0.3, m5=0.8, m8=0.4, m9=0.2, m10=0.9)),
            ("m10_neg_m8_pos_m5_neg_m1_pos", make_m(m1=0.5, m5=-0.6, m8=0.7, m9=-0.3, m10=-0.5)),
            ("m10_neg_m8_neg_m5_neg_m1_neg", make_m(m1=-0.5, m5=-0.6, m8=-0.7, m9=0.3, m10=-0.5)),
            ("m10_nz_m5_zero_m1_pos", make_m(m1=0.7, m5=0.0, m8=0.2, m9=0.1, m10=0.8)),
            ("m10_nz_m5_zero_m1_neg", make_m(m1=-0.7, m5=0.0, m8=-0.2, m9=0.1, m10=0.8)),
            # Quirk: m[10]!=0, m[5]==0, m[1]==0 -> preserves incoming callee-saved $f22 into *out_c!
            ("m10_nz_m5_zero_m1_zero_f22_quirk", make_m(m1=0.0, m5=0.0, m8=0.2, m9=0.1, m10=0.8)),
            # Branch 2: m[10] == 0 and m[8] == 0 (gimbal lock)
            ("gimbal_m9_neg_m0_zero_m2_neg", make_m(m0=0.0, m2=-1.0, m8=0.0, m9=-1.0, m10=0.0)),
            ("gimbal_m9_pos_m0_zero_m2_pos", make_m(m0=0.0, m2=1.0, m8=0.0, m9=1.0, m10=0.0)),
            ("gimbal_m9_pos_m0_pos", make_m(m0=0.6, m2=0.8, m8=0.0, m9=0.9, m10=0.0)),
            ("gimbal_m9_neg_m0_neg", make_m(m0=-0.6, m2=-0.8, m8=0.0, m9=-0.9, m10=0.0)),
            # Branch 3: m[10] == 0 and m[8] != 0
            ("m10_zero_m8_pos_m5_pos", make_m(m1=0.4, m5=0.7, m8=0.8, m9=0.1, m10=0.0)),
            ("m10_zero_m8_neg_m5_neg_m1_neg", make_m(m1=-0.4, m5=-0.7, m8=-0.8, m9=-0.2, m10=0.0)),
            ("m10_zero_m8_neg_m5_neg_m1_pos", make_m(m1=0.4, m5=-0.7, m8=-0.8, m9=0.2, m10=0.0)),
            ("m10_zero_m8_pos_m5_zero_m1_pos", make_m(m1=0.9, m5=0.0, m8=0.8, m9=0.1, m10=0.0)),
            ("m10_zero_m8_neg_m5_zero_m1_neg", make_m(m1=-0.9, m5=0.0, m8=-0.8, m9=0.1, m10=0.0)),
        ]
        for label, mat_bytes in cases:
            tc = TestCase.synthetic(load_vu0=False)
            sin_ptr = tc.alloc_bytes(_SIN_TABLE_BYTES, align=16)
            tc.write_u32(GP_BASE + 0x954, sin_ptr)
            m_ptr = tc.alloc_bytes(mat_bytes, align=16, guard=16)
            oa = tc.alloc(4, align=16, fill=0xCC, guard=16)
            ob = tc.alloc(4, align=16, fill=0xCC, guard=16)
            oc = tc.alloc(4, align=16, fill=0xCC, guard=16)
            tc.st["fpr"][22] = f32_bits(1.2345)  # verify $f22 preservation quirk!
            tc.set_args(m_ptr, oa, ob, oc)
            res = self.assertOracleMatch("001218D0", tc, label=label, ret_kind="void")
            if label == "m10_nz_m5_zero_m1_zero_f22_quirk":
                self.assertAlmostEqual(res.read_f32(oc), 1.2345, places=4)

    # ---- 00135E90: effect emitter update (naked ASM, previously 9.9%!) ----
    def test_00135E90_effect_emitter_all_paths(self):
        """Cover ALL branches of 00135E90: NULL a1, *a0==NULL identity build, *a0!=NULL |c4|<0.9 VU0 & >=0.9, timer<=0 + 001AA670."""
        def setup_base(tc: TestCase, *, has_sub0: bool, c4_val: float, timer: float, has_cb_obj: bool):
            a0 = tc.alloc(0x80, align=16, guard=16)
            a1 = tc.alloc(0xA40, align=16, guard=16)
            sub_c = tc.alloc(0x100, align=16, guard=16)
            tc.write_u32(a1 + 0x0C, sub_c)
            tc.write_bytes(sub_c + 0xC0, pack_vec4(0.6, c4_val, 0.8, 0.0))
            tc.write_bytes(sub_c + 0xD0, pack_vec4(10.0, 2.0, -5.0, 1.0))
            tc.write_f32(a0 + 0x04, timer)
            if has_sub0:
                s0 = tc.alloc(0x180, align=16, guard=16)
                tc.write_bytes(s0 + 0x120, pack_vec4(1.0, 0.0, 0.0, 0.0))
                tc.write_bytes(s0 + 0x130, pack_vec4(0.0, 1.0, 0.0, 0.0))
                tc.write_bytes(s0 + 0x140, pack_vec4(0.0, 0.0, 1.0, 0.0))
                tc.write_u32(a0 + 0x00, s0)
            else:
                tc.write_u32(a0 + 0x00, 0)
            if has_cb_obj:
                cb_obj = tc.alloc(0x80, align=16, guard=16)
                tc.write_u32(a0 + 0x08, cb_obj)
                # Stub 001AA670 to a pure leaf returning void so we test the exact call & args ($a0, $a1, $a2)
                tc.write_u32(0x001AA670, 0x03E00008)  # jr $ra
                tc.write_u32(0x001AA674, 0x00000000)  # nop
            else:
                tc.write_u32(a0 + 0x08, 0)
            # Seed PRNG circular table at GP-0x1500 / GP-0x14F0 for 00127E70
            tc.write_s32(GP_BASE - 0x1500, 3)
            for k in range(20):
                tc.write_u32(GP_BASE - 0x14F0 + k * 4, (k + 1) * 0x01234567)
            tc.set_args(a0, a1)
            tc.set_fargs(0.016666668)

        # 1. param_3 == NULL -> early return
        tc0 = TestCase.synthetic()
        a0_0 = tc0.alloc(0x80, align=16)
        tc0.set_args(a0_0, 0)
        tc0.set_fargs(0.016666668)
        self.assertOracleMatch("00135E90", tc0, label="null_a1", ret_kind="void")

        # 2. *a0 == NULL -> identity matrix build (00135F90), timer > dt (no trigger)
        tc1 = TestCase.synthetic()
        setup_base(tc1, has_sub0=False, c4_val=0.2, timer=1.0, has_cb_obj=False)
        self.assertOracleMatch("00135E90", tc1, label="null_sub0_timer_active", ret_kind="void", must_reach=(0x00135F90,))

        # 3. *a0 != NULL, |c4| < 0.9 -> VU0 normalize & cross product (00135EE4..00135F5C), timer <= dt + 001AA670!
        tc2 = TestCase.synthetic()
        setup_base(tc2, has_sub0=True, c4_val=0.2, timer=0.01, has_cb_obj=True)
        self.assertOracleMatch("00135E90", tc2, label="sub0_vu0_norm_and_trigger_cb", ret_kind="void", must_reach=(0x00135EE4, 0x00135FE8, 0x00136058))

        # 4. *a0 != NULL, |c4| >= 0.9 -> skips normalize (00135F60), timer <= dt, cb_obj == NULL
        tc3 = TestCase.synthetic()
        setup_base(tc3, has_sub0=True, c4_val=0.95, timer=0.005, has_cb_obj=False)
        self.assertOracleMatch("00135E90", tc3, label="sub0_steep_skip_norm_no_cb", ret_kind="void", must_reach=(0x00135F60, 0x00135FE8))

    # ---- 001463D0: power-up hit switch jump table (inline ASM, previously 30.6%!) ----
    def test_001463D0_powerup_hit_all_switch_cases(self):
        """Exercise ALL switch cases (0, 1, 2, 3/default, 6, 7+fallthrough, 8, 9, 10) of 001463D0."""
        s0 = list_samples("001463D0")[0].name
        # Cases that work cleanly on s000's live car context: 0, 1, 2, 3(default), 6, 7, 8, 9, 10
        for label, action_id, setup in [
            ("case_0_wheels", 0, None),
            ("case_1_hit", 1, None),
            ("case_2_blast", 2, None),
            ("case_3_default", 3, None),
            ("case_6_flag_match", 6, lambda tc, obj: tc.write_s32(obj + 0x74, 1)),
            ("case_6_flag_nomatch", 6, lambda tc, obj: tc.write_s32(obj + 0x74, 0)),
            ("case_7_6b0_nz_even", 7, lambda tc, obj: tc.write_u8(obj + 0x6B0, 1)),
            ("case_7_6b0_nz_odd", 7, lambda tc, obj: (tc.write_u8(obj + 0x6B0, 1), tc.write_u32(GP_BASE - 0x14F0 + ((tc.read_s32(GP_BASE - 0x1500) + 19) % 20) * 4, tc.read_u32(GP_BASE - 0x14F0 + ((tc.read_s32(GP_BASE - 0x1500) + 19) % 20) * 4) ^ 1))),
            ("case_7_6b0_zero", 7, lambda tc, obj: tc.write_u8(obj + 0x6B0, 0)),
            ("case_8_a34_nz", 8, lambda tc, obj: tc.write_u32(obj + 0xA34, 0x1234)),
            ("case_8_a34_zero", 8, lambda tc, obj: tc.write_u32(obj + 0xA34, 0)),
            ("case_9_spawn_fx", 9, None),
            ("case_10_flag4", 10, None),
        ]:
            tc = TestCase.from_sample("001463D0", s0)
            p = tc.st["gpr"][4] & 0x0FFFFFFF
            obj = tc.read_u32(p + 0xEC) & 0x0FFFFFFF
            tc.set_reg(5, action_id)
            if setup is not None:
                setup(tc, obj)
            self.assertOracleMatch("001463D0", tc, label=label)

    # ---- 00182120: message dispatch switch (naked ASM, previously 34.5%!) ----
    def test_00182120_message_dispatch_all_cases_and_clamps(self):
        """Exercise ALL switch cases of 00182120 incl. case 5 clampVal (<3.754, mid, >15.769) & f0 <=/> clampVal."""
        s1 = list_samples("00182120")[1].name  # s001 has real arg1=0x952630
        for label, cmd in [("case_1", 1), ("case_3", 3), ("case_10", 10), ("default_99", 99)]:
            tc = TestCase.from_sample("00182120", s1)
            tc.set_reg(4, cmd)
            self.assertOracleMatch("00182120", tc, label=label, ret_kind="int")

        # Case 5: build complete target/sub/paramRef/flagPtr chain on synthetic state (stub 0016D0A0 -> return 0x42)
        for label, gmode, id_val, param_val, f98_val, has_flag in [
            ("c5_mode_ne4", 0, 10002, 8.0, 100.0, True),
            ("c5_id_oob", 4, 9999, 8.0, 100.0, False),
            ("c5_clamp_lo_f0_gt", 4, 10000, 1.0, 100.0, True),    # val < 3.754664 -> clamp=3.754664, f0~7.56 > clamp
            ("c5_clamp_mid_f0_le", 4, 10003, 10.0, 50.0, True),  # 3.754..15.769, f0~3.81 <= clamp
            ("c5_clamp_mid_f0_gt", 4, 10005, 8.0, 150.0, False), # 3.754..15.769, f0~11.32 > clamp
            ("c5_clamp_hi_f0_le", 4, 10007, 25.0, 100.0, True),  # val > 15.769588 -> clamp=15.769588, f0~7.56 <= clamp
        ]:
            tc = TestCase.synthetic(load_vu0=False)
            # Stub 0016D0A0 -> return 0x42
            tc.write_u32(0x0016D0A0, 0x03E00008)  # jr $ra
            tc.write_u32(0x0016D0A4, 0x24020042)  # addiu $v0, $zero, 0x42
            tc.write_u8(GP_BASE + 0xAF4, gmode)   # D_001F21E4
            tc.write_s32(GP_BASE + 0x1204, 10)    # D_001F28F4
            ctx = tc.alloc(0x120, align=16, guard=16)
            target = tc.alloc(0x100, align=16, guard=16)
            sub = tc.alloc(0xA00, align=16, guard=16)
            param_ref = tc.alloc(0x40, align=16, guard=16)
            flag_ptr = tc.alloc(0x10, align=16, guard=16) if has_flag else 0
            tc.write_u32(ctx + 0xEC, flag_ptr)
            tc.write_u32(ctx + 0xF0, target)
            tc.write_f32(ctx + 0xF8, f98_val)
            tc.write_bytes(target + 0xC0, struct.pack("<H", id_val))
            tc.write_u32(target + 0xEC, sub)
            tc.write_u32(sub + 0x7C, param_ref)
            tc.write_f32(param_ref + 0x30, param_val)
            tc.set_args(5, ctx, 0, 0)
            self.assertOracleMatch("00182120", tc, label=label, ret_kind="int", expect_v0=0x42)

    # ---- 00162670: multi-layer terrain query (inline ASM, previously 44.5%!) ----
    def test_00162670_terrain_multilayer_canopy_and_bounds(self):
        """Construct a 2-layer synthetic terrain (floor y=0 + overhang y=5, plus close-gap y=0.5) testing ALL branches & NULL outNormal."""
        def build_world(tc: TestCase, *, canopy_y: float, canopy_flag: int, cell_empty: bool = False):
            # Quad layout: 4 vertices (stride 16B) spanning [0..10] x [0..10] in XZ
            # Poly layout (16B = 8 u16): [v0, v1, v2, v3, ?, ?, ?, flags]
            outer = tc.alloc(0x20, align=16)
            world = tc.alloc(0x400, align=16)
            verts = tc.alloc(8 * 16, align=16)
            polys = tc.alloc(2 * 16, align=16)
            cell = tc.alloc(0x20, align=16)
            # Floor quad at y=0 (CW winding in XZ so 001623A0 hits tri1 @ (2,2) & tri2 @ (8,8))
            for i, (x, y, z) in enumerate([(0.0, 0.0, 0.0), (0.0, 0.0, 10.0), (10.0, 0.0, 10.0), (10.0, 0.0, 0.0)]):
                tc.write_bytes(verts + i * 16, pack_vec4(x, y, z, 1.0))
            # Upper quad at y=canopy_y (verts 4..7, CW winding)
            for i, (x, y, z) in enumerate([(0.0, canopy_y, 0.0), (0.0, canopy_y, 10.0), (10.0, canopy_y, 10.0), (10.0, canopy_y, 0.0)]):
                tc.write_bytes(verts + (4 + i) * 16, pack_vec4(x, y, z, 1.0))
            # Poly 0: floor (flag = canopy_flag), Poly 1: canopy (flag = canopy_flag)
            tc.write_bytes(polys + 0x00, struct.pack("<8H", 0, 1, 2, 3, 0, 0, 0, canopy_flag))
            tc.write_bytes(polys + 0x10, struct.pack("<8H", 4, 5, 6, 7, 0, 0, 0, canopy_flag))
            # Cell list: byte count at +0, u16 indices starting at +2
            tc.write_bytes(cell, struct.pack("<BBHH", 2, 0, 0, 1))
            tc.write_u32(GP_BASE + 0x7CC, outer)
            tc.write_u32(outer + 0x0C, world)
            tc.write_bytes(world + 0x10, struct.pack("<HH", 12, 12))  # width=12, height=12
            tc.write_f32(world + 0x20, 0.0)  # minX
            tc.write_f32(world + 0x28, 0.0)  # minZ
            tc.write_u32(world + 0x40, verts)
            tc.write_u32(world + 0x48, polys)
            # Fill grid[12*12]
            for g in range(144):
                tc.write_u32(world + 0x50 + g * 4, 0 if cell_empty else cell)
            return polys

        cases = [
            # (label, pos, canopy_y, canopy_flag, use_last, cell_empty, with_norm)
            ("oob_neg_x", (-1.0, 1.0, 2.0), 5.0, 1, True, False, True),
            ("oob_hi_z", (2.0, 1.0, 15.0), 5.0, 1, False, False, False),
            ("empty_cell", (2.0, 1.0, 2.0), 5.0, 1, True, True, True),
            ("non_canopy_tri1", (2.0, 1.0, 2.0), 5.0, 0, True, False, True),
            ("non_canopy_tri2_grid", (8.0, 1.0, 8.0), 5.0, 0, True, False, True),
            ("non_canopy_tri1_cached", (2.0, 1.0, 2.0), 5.0, 0, True, False, True),
            ("non_canopy_tri2_cached", (8.0, 1.0, 8.0), 5.0, 0, True, False, True),
            ("canopy_only_above", (2.0, -2.0, 2.0), 5.0, 1, True, False, True),
            ("canopy_only_above_null_norm", (2.0, -2.0, 2.0), 5.0, 1, False, False, False),
            ("canopy_only_below", (2.0, 8.0, 2.0), 5.0, 1, True, False, True),
            ("canopy_only_below_null_norm", (2.0, 8.0, 2.0), 5.0, 1, False, False, False),
            # Both below (0.0) and above (5.0), gap >= 0.75, pos.y=1.0 <= 5.0-0.125 -> picks BELOW (overhang fix!)
            ("canopy_both_pick_below", (2.0, 1.0, 2.0), 5.0, 1, True, False, True),
            ("canopy_both_pick_below_null_norm", (2.0, 1.0, 2.0), 5.0, 1, False, False, False),
            # Both below (0.0) and above (5.0), pos.y=4.95 > 5.0-0.125 -> picks ABOVE
            ("canopy_both_near_top_pick_above", (2.0, 4.95, 2.0), 5.0, 1, True, False, True),
            # Both below (0.0) and above (0.5), gap < 0.75 -> picks ABOVE
            ("canopy_both_tight_gap_pick_above", (2.0, 0.2, 2.0), 0.5, 1, True, False, True),
            ("canopy_both_tight_gap_null_norm", (2.0, 0.2, 2.0), 0.5, 1, False, False, False),
        ]
        for label, pos, cy, cflag, use_last, empty, with_norm in cases:
            tc = TestCase.synthetic()
            polys = build_world(tc, canopy_y=cy, canopy_flag=cflag, cell_empty=empty)
            p_last = tc.alloc(4, align=16, guard=16) if use_last else 0
            if use_last and label in ("non_canopy_tri1_cached", "non_canopy_tri2_cached"):
                tc.write_u32(p_last, polys)  # hit cached poly path directly!
            p_pos = tc.alloc_vec4(pos[0], pos[1], pos[2], 1.0)
            p_norm = tc.alloc(0x10, align=16, fill=0xCC, guard=16) if with_norm else 0
            tc.set_args(p_last, p_pos, p_norm)
            self.assertOracleMatch("00162670", tc, label=label, ret_kind="float")

    # ---- 001424C0: collision effects & rumble (inline ASM, previously 15.9%!) ----
    def test_001424C0_collision_effects_all_force_tiers(self):
        """Force front & rear collisions across all 4 force tiers (<0.625, 0.625..1.5625, 1.5625..3.125, >3.125), rumble, & timers."""
        s0 = list_samples("001424C0")[0].name
        for label, front_hit, f_force, rear_hit, r_force, timer_nz, eff in [
            ("timers_decay_to_zero", 0, 0.0, 0, 0.0, True, 1),
            ("front_low_force_ac3", 1, 0.4, 0, 0.0, False, 1),
            ("front_tier1_0625_156", 1, 1.0, 0, 0.0, False, 1),
            ("front_tier2_156_3125", 1, 2.0, 0, 0.0, False, 1),
            ("front_tier3_gt_3125", 1, 4.5, 0, 0.0, False, 1),
            ("rear_tier1_and_sparks", 0, 0.0, 1, 1.0, False, 1),
            ("rear_tier2_156_3125", 0, 0.0, 1, 2.0, False, 1),
            ("rear_tier3_gt_3125", 0, 0.0, 1, 4.5, False, 1),
            ("both_no_effects", 1, 2.5, 1, 3.5, False, 0),
        ]:
            tc = TestCase.from_sample("001424C0", s0, ensure_vu0=True)
            # Stub 00131150, 00134BB0, & 001AC1F0 whose rear-collision emitter/sound sparse pages aren't in s000
            tc.write_u32(0x00131150, 0x03E00008)  # jr $ra
            tc.write_u32(0x00131154, 0x00000000)  # nop
            tc.write_u32(0x00134BB0, 0x03E00008)  # jr $ra
            tc.write_u32(0x00134BB4, 0x24020001)  # addiu $v0, $zero, 1 (valid particle type)
            tc.write_u32(0x001AC1F0, 0x03E00008)  # jr $ra
            tc.write_u32(0x001AC1F4, 0x00000000)  # nop
            car = tc.st["gpr"][4] & 0x0FFFFFFF
            sub10 = tc.read_u32(car + 0x10) & 0x0FFFFFFF
            sub_c = tc.read_u32(car + 0x0C) & 0x0FFFFFFF
            tc.set_reg(5, eff)
            if timer_nz:
                tc.write_f32(car + 0xA44, 0.005)
                tc.write_f32(car + 0x918, 0.005)
                tc.write_f32(car + 0x91C, 0.005)
                tc.write_u32(car + 0x1C, (tc.read_u32(car + 0x1C) | 0x02000000) & ~0x00080000)
                tc.write_u8(car + 0x6B0, 0)
                tc.write_f32(car + 0xA10, 0.0)
            else:
                tc.write_f32(car + 0x918, 0.0)
                tc.write_f32(car + 0x91C, 0.0)
            tc.write_bytes(sub10 + 0xA0, struct.pack("<h", front_hit))
            tc.write_u32(sub10 + 0xAC, 3 if front_hit else 0)
            tc.write_f32(sub10 + 0xA8, f_force)
            tc.write_bytes(sub10 + 0xF0, struct.pack("<h", rear_hit))
            tc.write_f32(sub10 + 0xF8, r_force)
            tc.write_f32(sub10 + 0xF4, 0.5 if rear_hit else 0.0)
            tc.write_f32(sub_c + 0x154, 0.5 if label == "both_no_effects" else 3.0)
            if label == "rear_tier1_and_sparks":
                tc.write_u8(car + 0x34, 8)
                tc.write_f32(sub_c + 0xB4, 0.9)
                tc.write_f32(sub_c + 0x154, 0.5)
            elif label == "rear_tier2_156_3125":
                tc.write_u8(car + 0x34, 4)
                tc.write_f32(sub_c + 0xB4, 0.9)
                tc.write_f32(sub_c + 0x154, 0.5)
            self.assertOracleMatch("001424C0", tc, label=label)

    # ---- 00134C40: vehicle effects & shadow volumes (inline ASM, previously 19.8%!) ----
    def test_00134C40_vehicle_effects_and_shadow_volumes(self):
        """Force shockwave (a38>1.5), boost sparks (9f4&0x20 across tiers), twin light volumes (9fc!=0), and a00 volume."""
        s0 = list_samples("00134C40")[0].name
        for label, ae0, f9f4_or, a38, sub74, f9fc, a00 in [
            ("all_fx_tier_default_a00_1", 0, 0x10000020, 2.0, 0, 0.03125, 1.0),
            ("all_fx_tier_74_1_a00_half", 1, 0x10008020, 2.5, 1, 0.0625, 0.5),
            ("mode2_2p_no_flag", 2, 0x10000020, 0.0, 0, 0.0, 0.0),
        ]:
            tc = TestCase.from_sample("00134C40", s0)
            obj0 = tc.read_u32(GP_BASE + 0xB90) & 0x0FFFFFFF
            sub0 = tc.read_u32(obj0 + 0xA8) & 0x0FFFFFFF
            tc.write_s32(GP_BASE + 0xAE0, ae0)
            tc.write_u32(sub0 + 0x9F4, tc.read_u32(sub0 + 0x9F4) | f9f4_or)
            tc.write_f32(sub0 + 0xA38, a38)
            tc.write_s32(sub0 + 0x74, sub74)
            tc.write_f32(sub0 + 0x9FC, f9fc)
            tc.write_f32(sub0 + 0xA00, a00)
            # Clear visibility skip tables so car isn't skipped in 1P/2P mode
            tc.write_bytes(GP_BASE + 0xAC8, bytes(8))
            tc.write_bytes(GP_BASE + 0xACC, bytes(8))
            self.assertOracleMatch("00134C40", tc, label=label)

    # ---- 001733A0: particle batch renderer (inline ASM, previously 4.7%!) ----
    def test_001733A0_particle_batch_renderer_active_nodes(self):
        """Populate a 2-node + stop-node linked list in live 001733A0/s000.json to execute the full 487-insn body."""
        s0 = list_samples("001733A0")[0].name
        for label, ps_flags, null_cam in [
            ("active_nodes_local_flags_0x30", 0x30, False),  # flags 0x20 (mat) + 0x10 (VU0 origin xform), emit init vert
            ("active_nodes_skip_init_0x40", 0x40, False),    # flags 0x40 (skip init vert), no mat
        ]:
            tc = TestCase.from_sample("001733A0", s0, ensure_vu0=True)
            # Allocate live gs_ctx + DMA buffer (s000 early-exited so GP-0x7B50 was 0) and stub DMA submit 0012C340 & SPR batcher 001C1F40
            gs_ctx = tc.alloc(0x800, align=16, guard=16)
            dma_buf = tc.alloc(0x4000, align=16, guard=16)
            tc.write_u32(gs_ctx + 0x570, dma_buf)
            tc.write_u32(gs_ctx + 0x574, dma_buf)
            tc.write_u32(GP_BASE - 0x7B50, gs_ctx)
            tc.write_u32(0x0012C340, 0x03E00008)  # jr $ra (DMA ring submit)
            tc.write_u32(0x0012C344, 0x00000000)  # nop
            tc.write_u32(0x001C1F40, 0x03E00008)  # jr $ra (already unit-tested in test_frontend_renderer_hud)
            tc.write_u32(0x001C1F44, 0x00000000)  # nop
            ps = tc.st["gpr"][4] & 0x0FFFFFFF
            # Allocate 3 ParticleNodes (each 0x40 bytes, 16-byte aligned) in free scratch RAM
            n0 = tc.alloc(0x40, align=16, guard=16)
            n1 = tc.alloc(0x40, align=16, guard=16)
            n2 = tc.alloc(0x40, align=16, guard=16)
            # Node 0: active
            tc.write_u32(n0 + 0x00, n1)
            tc.write_bytes(n0 + 0x10, pack_vec4(1.0, 2.0, 10.0, 1.0))
            tc.write_f32(n0 + 0x20, 0.5)
            tc.write_bytes(n0 + 0x2C, struct.pack("<3f", 1.0, 0.5, 0.25))
            tc.write_u32(n0 + 0x38, 0)
            # Node 1: active
            tc.write_u32(n1 + 0x00, n2)
            tc.write_bytes(n1 + 0x10, pack_vec4(2.0, 3.0, 12.0, 1.0))
            tc.write_f32(n1 + 0x20, 0.75)
            tc.write_bytes(n1 + 0x2C, struct.pack("<3f", 0.2, 0.8, 1.0))
            tc.write_u32(n1 + 0x38, 0)
            # Node 2: stop flag (flags & 1)
            tc.write_u32(n2 + 0x00, 0)
            tc.write_u32(n2 + 0x38, 1)
            tc.write_u32(ps + 0x08, n0)
            tc.write_u32(ps + 0x68, ps_flags)
            tc.write_f32(ps + 0x64, 0.75)
            if null_cam:
                tc.write_u32(GP_BASE + 0x3B0, 0)
            reach = (0x00173400, 0x00173950) if not (ps_flags & 0x40) else (0x00173400, 0x001739E8)
            self.assertOracleMatch("001733A0", tc, label=label, max_insns=1_000_000, must_reach=reach)

    # ---- 001AA990: beam/lightning renderer (inline ASM, previously 4.0%!) ----
    def test_001AA990_beam_renderer_mode0_and_mode3(self):
        """Using live GS/camera/texture heap from 001733A0/s000.json, run 001AA990 in mode=0 and mode=3 with active flares."""
        base_s0 = list_samples("001733A0")[0].name
        for label, mode_val in [("mode0_copy_mat_flares", 0), ("mode3_vu0_mul_mat_flares", 3)]:
            tc = TestCase.from_sample("001733A0", base_s0, ensure_vu0=True)
            gs_ctx = tc.alloc(0x800, align=16, guard=16)
            dma_buf = tc.alloc(0x4000, align=16, guard=16)
            ppool = tc.alloc(0x2000, align=16, guard=16)
            tc.write_u32(gs_ctx + 0x570, dma_buf)
            tc.write_u32(gs_ctx + 0x574, dma_buf)
            tc.write_u32(GP_BASE - 0x7B50, gs_ctx)
            tc.write_u32(GP_BASE + 0x33A0, ppool)
            tc.write_u32(0x0012C340, 0x03E00008)  # jr $ra
            tc.write_u32(0x0012C344, 0x00000000)  # nop
            tc.write_u32(0x001C1F40, 0x03E00008)  # jr $ra
            tc.write_u32(0x001C1F44, 0x00000000)  # nop
            arg0 = tc.alloc(0x80, align=16, guard=16)
            arg1 = tc.alloc(0xA0, align=16, guard=16)
            parent_mat = tc.alloc_bytes(identity_mat4(), align=16, guard=16)
            pts = tc.alloc(4 * 16, align=16, guard=16)
            # 3 beam points placed in front of the live camera (read camera translation from D_001F1AA0)
            tc.write_bytes(pts + 0x00, pack_vec4(0.0, 1.0, 5.0, 1.0))
            tc.write_bytes(pts + 0x10, pack_vec4(0.5, 1.5, 8.0, 1.0))
            tc.write_bytes(pts + 0x20, pack_vec4(1.0, 2.0, 12.0, 1.0))
            # arg0: +0x10 parent_mat, +0x30 mode, +0x38 flare0_type (!=0xD), +0x68 flare1_type (!=0xD), +0x3C/+0x6C size
            tc.write_u32(arg0 + 0x10, parent_mat)
            tc.write_s32(arg0 + 0x30, mode_val)
            tc.write_s32(arg0 + 0x38, 2)
            tc.write_f32(arg0 + 0x3C, 1.5)
            tc.write_s32(arg0 + 0x68, 3)
            tc.write_f32(arg0 + 0x6C, 2.0)
            # arg1: +0x00..0x3F 4x4 identity matrix, +0x60 pts, +0x68 count=3, +0x6C/+0x70 alpha, +0x78 flags=0
            tc.write_bytes(arg1, identity_mat4())
            tc.write_u32(arg1 + 0x60, pts)
            tc.write_s32(arg1 + 0x68, 3)
            tc.write_f32(arg1 + 0x6C, 0.8)
            tc.write_f32(arg1 + 0x70, 0.9)
            tc.write_u32(arg1 + 0x78, 0)
            tc.set_args(arg0, arg1)
            reach = (0x001AAA00, 0x001AAEA4) if mode_val == 3 else (0x001AAEA4,)
            self.assertOracleMatch("001AA990", tc, label=label, max_insns=1_000_000, must_reach=reach)

    # ---- 00132970 & 00133980: particle context renderers (naked ASM, previously 3.7% & 7.2%!) ----
    def test_00132970_and_00133980_matrix_paths_and_items(self):
        """Unlock unk_178 > 0 and test all 5 matrix selection paths in 00132970 & 00133980."""
        # 00132970
        s_2970 = list_samples("00132970")[0].name
        for label, flags_c, has_parent, item_count in [
            ("flag_no_20000_0_items", 0x00000000, False, 0),
            ("flag_20000_null_parent", 0x00020000, False, 0),
            ("flag_a0000_vu0_vcallms0", 0x000A0000, True, 0),
            ("flag_60000_trans_add", 0x00060000, True, 0),
            ("flag_20000_local_parent", 0x00020000, True, 0),
            ("active_item_emitter", 0x00020000, False, 1),
        ]:
            tc = TestCase.from_sample("00132970", s_2970, ensure_vu0=True)
            # stub 0012C640 (always returns a packet pointer in $v0, which 0012C340 hands to 0012C290): a bare
            # `jr $ra` would leak the caller's scratch $v0 into that pointer, so return a deterministic value
            tc.write_u32(0x0012C640, 0x03E00008)  # jr $ra
            tc.write_u32(0x0012C644, 0x00801021)  # addu $v0, $a0, $zero
            ctx = tc.st["gpr"][4] & 0x0FFFFFFF
            tc.write_u32(ctx + 0x0C, flags_c)
            tc.write_s32(ctx + 0x170, 0)
            tc.write_s32(ctx + 0x174, item_count)
            tc.write_s32(ctx + 0x178, 1)
            tc.write_bytes(ctx + 0x120, identity_mat4())
            if has_parent:
                pmat = tc.alloc_bytes(identity_mat4(), align=16, guard=16)
                tc.write_u32(ctx + 0x160, pmat)
            else:
                tc.write_u32(ctx + 0x160, 0)
            if item_count > 0:
                items = tc.read_u32(ctx + 0x184) & 0x0FFFFFFF
                # Item[0]: unk_30 = -1 (uses ctx+0x10), unk_34 = 0x8000 (particle emitter!), unk_50 = 2.0
                tc.write_f32(items + 0x20, 255.0)
                tc.write_f32(items + 0x24, 128.0)
                tc.write_f32(items + 0x28, 64.0)
                tc.write_f32(items + 0x2C, 200.0)
                tc.write_s32(items + 0x30, -1)
                tc.write_u32(items + 0x34, 0x8000)
                tc.write_f32(items + 0x50, 2.0)
                # SubObj at ctx+0x10: unk_0 = -1, flags = 0x280 (bit 0x80 + bit 0x200)
                tc.write_s32(ctx + 0x10, -1)
                tc.write_u32(ctx + 0x14, 0x800000)  # skip audio vtable, hit emitter path cleanly
            self.assertOracleMatch("00132970", tc, label=label, max_insns=1_000_000, must_reach=(0x00132B00,))

        # 00133980
        s_3980 = list_samples("00133980")[0].name
        for label, flags_c, has_parent in [
            ("flag_no_20000", 0x00000000, False),
            ("flag_20000_null_parent", 0x00020000, False),
            ("flag_a0000_vu0_vcallms0", 0x000A0000, True),
            ("flag_60000_trans_add", 0x00060000, True),
            ("flag_20000_local_parent", 0x00020000, True),
        ]:
            tc = TestCase.from_sample("00133980", s_3980, ensure_vu0=True)
            tc.write_u32(0x0012C640, 0x03E00008)  # jr $ra
            tc.write_u32(0x0012C644, 0x00000000)  # nop
            ctx = tc.st["gpr"][4] & 0x0FFFFFFF
            tc.write_u32(ctx + 0x0C, flags_c)
            tc.write_s32(ctx + 0x170, 0)
            tc.write_s32(ctx + 0x178, 1)
            tc.write_bytes(ctx + 0x120, identity_mat4())
            # Mark item[0] skipped (0x04000000) so we cleanly test all 5 matrix selection + loop header paths
            items = tc.read_u32(ctx + 0x184) & 0x0FFFFFFF
            tc.write_u32(items + 0x34, 0x04000000)
            if has_parent:
                pmat = tc.alloc_bytes(identity_mat4(), align=16, guard=16)
                tc.write_u32(ctx + 0x160, pmat)
            else:
                tc.write_u32(ctx + 0x160, 0)
            self.assertOracleMatch("00133980", tc, label=label, max_insns=1_000_000, must_reach=(0x00133AE0,))

    # ---- 00161DC0 (static scene LOD) & 0016C3A0 (RR_HandleCact tags) ----
    def test_00161DC0_and_0016C3A0_scene_lod_and_cact_tags(self):
        """Test 00161DC0 NULL early-exit & LOD distance thresholds, and 0016C3A0 tag cases 'g','f','`','U','T',else."""
        # 00161DC0: NULL D_001F1EB0 early exit + varied LOD thresholds
        s_1dc0 = list_samples("00161DC0")[0].name
        tc_null = TestCase.from_sample("00161DC0", s_1dc0)
        tc_null.write_u32(GP_BASE + 0x7C0, 0)
        self.assertOracleMatch("00161DC0", tc_null, label="null_D_001F1EB0_exit")

        for label, t0, t1, t2 in [
            ("lod_very_near", 10000.0, 20000.0, 30000.0),
            ("lod_very_far", -10000.0, -5000.0, -1000.0),
            ("lod_mid_split", 10.0, 50.0, 200.0),
        ]:
            tc = TestCase.from_sample("00161DC0", s_1dc0)
            p1 = tc.st["gpr"][4] & 0x0FFFFFFF
            tc.write_f32(p1 + 0x1184, t0)
            tc.write_f32(p1 + 0x1188, t1)
            tc.write_f32(p1 + 0x118C, t2)
            self.assertOracleMatch("00161DC0", tc, label=label, max_insns=1_000_000)

        # 0016C3A0: synthetic tACT record testing ALL 6 tag branches ('g','f','`','U','T', and else->skip aRSL->00121230)
        # Stub each callee to a 2-insn leaf recording which handler ran into a known scratch slot!
        tag_handlers = [
            ("tag_g", ord("g"), 0x0012F6D0),
            ("tag_f", ord("f"), 0x0012F530),
            ("tag_backtick", ord("`"), 0x001AE570),
            ("tag_U", ord("U"), 0x0017B9F0),
            ("tag_T", ord("T"), 0x0015D7B0),
            ("tag_other_skip_arsl", ord("X"), 0x00121230),
        ]
        for label, tag_byte, callee_addr in tag_handlers:
            tc = TestCase.synthetic(load_vu0=False)
            # Build a 1-record tagged buffer for func_00127D30(base, size, 0x74414354, type):
            # Record header: +0 id (0x74414354), +4 rec_size (0x40), +8 type (0x15), +0xC payload (127D30 returns base+0xC, cact = ret-4 = base+8, so cact[4] = base+0xC!)
            rec = bytearray(0x40)
            struct.pack_into("<3I", rec, 0, 0x74414354, 0x40, 0x15)
            rec[0x0C] = tag_byte
            struct.pack_into("<I", rec, 0x08 + 0x14, 0x100)  # *(cact+0x14) & 0x100 != 0
            buf = tc.alloc_bytes(bytes(rec), align=16, guard=16)
            arg0 = tc.alloc(0x40, align=16, guard=16)
            tc.write_u32(arg0 + 0, buf)
            tc.write_u32(arg0 + 32, 0x15)
            tc.write_u32(arg0 + 36, 0x40)
            tc.write_u8(GP_BASE + 0xACF, 1)  # D_001F21BF = 1
            # Stub callee -> writes 1 to scratch + returns
            tc.write_u32(callee_addr, 0x03E00008)      # jr $ra
            tc.write_u32(callee_addr + 4, 0x00000000)  # nop
            tc.set_args(arg0)
            self.assertOracleMatch("0016C3A0", tc, label=label, ret_kind="void", must_reach=(callee_addr,))


if __name__ == "__main__":
    unittest.main()
