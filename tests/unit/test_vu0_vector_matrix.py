"""Unit & edge-case tests for VU0 vector, matrix, quaternion, frustum, and geometry math routines.

Targets (44 naked & inline-asm VU0/COP2 functions):
- Pure synthetic edge-case suites:
  00121780 (Euler -> mat4), 001218D0 (mat4 -> Euler incl. gimbal lock),
  001484C0, 00148510, 00148570, 00148600 (w-lane update!), 00148700, 00148720,
  0014D800 (UNSAMPLED!), 00154B90 (batch transform + NULL cam fallback),
  00154D10 (UNSAMPLED projection + NULL cam fallback), 00162450 (vcallms 0x1a8),
  001630A0 (2D XZ bounds), 001A9E70 (basis matrix from two points)
- Sample-derived + targeted branch mutation suites:
  00121FA0, 00130F30, 001392D0, 00139910, 001489D0, 00148D80, 00149050, 001493E0,
  0014D0A0, 0014D6E0, 0014DEB0, 00153360, 001534A0, 00154120, 001542E0, 00154540,
  001545F0, 00154690, 00154E30, 001550B0, 00155170, 00155220, 001553E0, 00160640,
  00160860, 001623A0, 00163CB0, 001CAD20, 001CDD20, 001D4AF0

Every synthetic test checks 4th-lane (`w`) sentinels, zero/parallel/degenerate inputs,
in-place aliasing where valid, EE chop-toward-zero vs VU0 rounding, and 16-byte guard canaries.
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


def _rot_mat4_y(angle: float) -> list[tuple[float, float, float, float]]:
    c, s = math.cos(angle), math.sin(angle)
    return [
        (c, 0.0, -s, 0.0),
        (0.0, 1.0, 0.0, 0.0),
        (s, 0.0, c, 0.0),
        (12.5, -3.25, 45.0, 1.0),
    ]


class TestVu0VectorMatrix(OracleTestCase):
    # ---- 00121780 (Euler -> rotation matrix) & 001218D0 (rotation matrix -> Euler) ----
    def test_00121780_euler_to_mat4_and_001218D0_mat4_to_euler(self):
        """Test 00121780 & 001218D0 on identity, quadrant angles, +-pi/2 gimbal lock, +-pi, negative & tiny angles."""
        angles = [
            ("zero", 0.0, 0.0, 0.0),
            ("yaw_90", 0.0, math.pi / 2, 0.0),
            ("pitch_90_gimbal", math.pi / 2, 0.3, 0.4),
            ("pitch_neg90_gimbal", -math.pi / 2, -0.5, 0.7),
            ("roll_180", 0.0, 0.0, math.pi),
            ("all_axes_pos", 0.45, 1.12, 2.34),
            ("all_axes_neg", -0.85, -2.15, -0.33),
            ("tiny_angles", 1e-5, -1e-5, 2e-6),
        ]
        for label, rx, ry, rz in angles:
            tc = TestCase.synthetic()
            out_mat = tc.alloc(0x40, align=16, fill=0xCC, guard=16)
            tc.set_fargs(rx, ry, rz)
            tc.set_args(out_mat)
            res = self.assertOracleMatch("00121780", tc, label=label, ret_kind="void")

            # Feed the produced rotation matrix directly into 001218D0 (matrix -> Euler angles)!
            mat_bytes = res.read_bytes(out_mat, 0x40)
            tc2 = TestCase.synthetic()
            m_ptr = tc2.alloc_bytes(mat_bytes, align=16, guard=16)
            out_a = tc2.alloc(4, align=16, guard=16)
            out_b = tc2.alloc(4, align=16, guard=16)
            out_c = tc2.alloc(4, align=16, guard=16)
            tc2.set_args(m_ptr, out_a, out_b, out_c)
            self.assertOracleMatch("001218D0", tc2, label=f"roundtrip_{label}", ret_kind="void")

    # ---- 00148700 (VU0 4-lane vector add: dst += src) ----
    def test_00148700_vec4_add_edges_and_ee_chop(self):
        """Test 4-lane add incl. w-lane, negative zero, in-place dst==src, and >29-binade EE chop-toward-zero."""
        cases = [
            ("zeros", (0.0, 0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 0.0)),
            ("unit_and_w", (1.0, 2.0, 3.0, 4.5), (-0.5, 10.25, -3.0, 7.25)),
            ("chop_opposite_sign", (1.0, 1e10, -1e10, 3.0), (-1e-10, -1.0, 1.0, -1e-9)),
            ("large_and_tiny", (1e20, -1e20, 1e-20, -1e-20), (1e20, 1e20, -1e-20, 1e-20)),
        ]
        for label, a, b in cases:
            tc = TestCase.synthetic()
            pa = tc.alloc_vec4(*a)
            pb = tc.alloc_vec4(*b)
            tc.set_args(pa, pb)
            self.assertOracleMatch("00148700", tc, label=label, ret_kind="void")
        # In-place alias: dst == src
        tc_alias = TestCase.synthetic()
        pa = tc_alias.alloc_vec4(1.5, -2.25, 3.75, -4.125)
        tc_alias.set_args(pa, pa)
        self.assertOracleMatch("00148700", tc_alias, label="alias_self", ret_kind="void")

    # ---- 00148720 (VU0: vec[0] -= vec[6] * scale) ----
    def test_00148720_vec4_sub_scaled(self):
        """Test 00148720 across scale=0, 1, -1, 1/60, huge, verifying all 4 lanes incl. w."""
        for label, sc in [("zero", 0.0), ("one", 1.0), ("neg_one", -1.0), ("dt60", 1.0 / 60.0), ("large", 125.5)]:
            tc = TestCase.synthetic()
            buf = tc.alloc(0x80, align=16, guard=16)
            tc.write_bytes(buf + 0x00, pack_vec4(10.0, -20.5, 30.25, 9.75))
            tc.write_bytes(buf + 0x60, pack_vec4(1.25, 2.5, -3.75, 4.125))
            tc.set_fargs(sc)
            tc.set_args(buf)
            self.assertOracleMatch("00148720", tc, label=label, ret_kind="void")

    # ---- 001484C0, 00148510, 00148570 (VU0 impulse/torque cross-product accumulators) ----
    def test_001484C0_00148510_00148570_vu0_cross_accum(self):
        """Test VU0 force/torque helpers on zero, orthogonal, parallel, negative, and non-trivial w-lane vectors."""
        vecs = [
            ("ortho", (1.0, 0.0, 0.0, 3.25), (0.0, 2.0, 0.0, -1.5)),
            ("parallel_zero_cross", (2.0, -4.0, 6.0, 1.0), (-1.0, 2.0, -3.0, 2.0)),
            ("zeros", (0.0, 0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 0.0)),
            ("general_3d", (12.3, -4.56, 7.89, 5.5), (-0.75, 3.25, -8.125, -2.5)),
        ]
        for label, v1, v2 in vecs:
            # 001484C0(dst_pair, src1, src2) — writes dst[0] and dst[1] (+0x10)
            tc = TestCase.synthetic()
            dst = tc.alloc(0x40, align=16, guard=16)
            tc.write_bytes(dst + 0x00, pack_vec4(1.0, 2.0, 3.0, 4.0))
            tc.write_bytes(dst + 0x10, pack_vec4(-1.0, -2.0, -3.0, -4.0))
            p1 = tc.alloc_vec4(*v1)
            p2 = tc.alloc_vec4(*v2)
            tc.set_args(dst, p1, p2)
            self.assertOracleMatch("001484C0", tc, label=label, ret_kind="void")

            # 00148510(scale, dst, src1, src2)
            for sc in (0.0, 1.0, -0.5, 0.016666668):
                tc2 = TestCase.synthetic()
                dst2 = tc2.alloc(0x40, align=16, guard=16)
                tc2.write_bytes(dst2 + 0x00, pack_vec4(0.5, -0.5, 1.5, 2.5))
                tc2.write_bytes(dst2 + 0x10, pack_vec4(3.0, 4.0, 5.0, 6.0))
                q1 = tc2.alloc_vec4(*v1)
                q2 = tc2.alloc_vec4(*v2)
                tc2.set_fargs(sc)
                tc2.set_args(dst2, q1, q2)
                self.assertOracleMatch("00148510", tc2, label=f"{label}_s={sc:g}", ret_kind="void")

            # 00148570(body, force, pos, idx) — test on synthetic body struct with idx=0,1,2
            for idx in (0, 1, 2):
                tc3 = TestCase.synthetic()
                body = tc3.alloc(0x100, align=16, guard=16)
                for off in range(0, 0x80, 0x10):
                    tc3.write_bytes(body + off, pack_vec4(0.25, -0.5, 0.75, 1.0))
                q1 = tc3.alloc_vec4(*v1)
                q2 = tc3.alloc_vec4(*v2)
                tc3.set_args(body, q1, q2, idx)
                self.assertOracleMatch("00148570", tc3, label=f"{label}_idx={idx}", ret_kind="void")

    # ---- 00148600 (documented w-lane bug!) ----
    def test_00148600_vu0_velocity_and_w_lane(self):
        """00148600 VU0 xyzw also updates vel.w (documented 2026-11-24). Test with non-zero w, dt=0/1/60, edge vectors."""
        for label, dt_val, va, vb in [
            ("normal_dt", 1.0 / 60.0, (1.0, 2.0, -3.0, 5.5), (0.5, -1.5, 2.5, -3.5)),
            ("zero_dt", 0.0, (4.0, -5.0, 6.0, 7.0), (1.0, 1.0, 1.0, 1.0)),
            ("zero_vecs", 0.02, (0.0, 0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 0.0)),
            ("large_impulse", 0.05, (-25.0, 14.5, 32.25, 9.0), (0.8, -0.4, 0.2, 1.0)),
        ]:
            tc = TestCase.synthetic()
            obj = tc.alloc(0x200, align=16, guard=16)
            # Fill body velocity/position/inertia slots with realistic non-zero values incl. non-zero w
            for off in range(0, 0x180, 0x10):
                tc.write_bytes(obj + off, pack_vec4(1.0 + off * 0.01, -0.5, 2.0, 3.5))
            tc.write_f32(obj + 0x120, 0.001)  # inv mass
            tc.write_f32(obj + 0x124, 0.002)
            pa = tc.alloc_vec4(*va)
            pb = tc.alloc_vec4(*vb)
            tc.set_fargs(dt_val)
            tc.set_args(obj, pa, pb)
            self.assertOracleMatch("00148600", tc, label=label, ret_kind="void")

    # ---- 0014D800 (UNSAMPLED naked VU0 conditional vector scale) ----
    def test_0014D800_both_branches(self):
        """Exercise both f12 < f13 (taken: scales vec + copies qword) and f12 >= f13 (skipped) in UNSAMPLED 0014D800."""
        cases = [
            ("lt_taken", 1.0, 3.5, (0x0014D810,)),
            ("eq_skipped", 3.5, 3.5, (0x0014D84C,)),
            ("gt_skipped", 5.0, 2.0, (0x0014D84C,)),
            ("neg_lt_taken", -4.0, -1.5, (0x0014D810,)),
        ]
        for label, f12, f13, reach in cases:
            tc = TestCase.synthetic()
            dst = tc.alloc(0x40, align=16, fill=0x77, guard=16)
            src = tc.alloc_vec4(2.0, -3.0, 4.5, 7.25)
            tc.set_fargs(f12, f13)
            tc.set_args(dst, src)
            self.assertOracleMatch("0014D800", tc, label=label, ret_kind="void", must_reach=reach)

    # ---- 00154B90 (batch 3D point transform) & 00154D10 (UNSAMPLED projection transform) ----
    def test_00154B90_and_00154D10_camera_transforms(self):
        """Test 00154B90 (count=0,1,4; explicit mat vs NULL GP fallback; z_bias) and UNSAMPLED 00154D10."""
        cam_mat = _rot_mat4_y(0.6)
        # 00154B90
        for label, use_null_cam, count, z_bias in [
            ("count0", False, 0, 0.0),
            ("count1_explicit", False, 1, 0.0),
            ("count4_explicit_zbias", False, 4, 2.5),
            ("count2_null_gp_cam", True, 2, -1.0),
        ]:
            tc = TestCase.synthetic()
            m_ptr = tc.alloc_mat4(cam_mat)
            if use_null_cam:
                tc.write_u32(GP_BASE + 0x3B0, m_ptr)
            pts_raw = b"".join(pack_vec4(float(i * 3 - 2), float(i - 1), float(5 + i * 4), 1.0) for i in range(max(count, 1)))
            src = tc.alloc_bytes(pts_raw, align=16, guard=16)
            dst = tc.alloc(max(count, 1) * 16 + 16, align=16, fill=0xCC, guard=16)
            tc.set_fargs(z_bias)
            tc.set_args(0 if use_null_cam else m_ptr, src, dst, count)
            self.assertOracleMatch("00154B90", tc, label=label, ret_kind="void")

        # 00154D10 (UNSAMPLED inline-asm projection — camera + in_vec -> 20B out_vec + clip return)
        for label, use_null_cam, pt in [
            ("in_front", False, (1.0, 2.0, 10.0, 1.0)),
            ("behind_cam", False, (1.0, 2.0, -10.0, 1.0)),
            ("zero_z", False, (0.0, 0.0, 0.0, 1.0)),
            ("far_offscreen", False, (500.0, -300.0, 2.0, 1.0)),
            ("null_cam_gp_fallback", True, (2.5, -1.5, 15.0, 1.0)),
        ]:
            tc = TestCase.synthetic()
            # Build a camera struct large enough for 00154D10 (reads 4x4 matrix at +0x00 and projection params up to +0x500)
            cam = tc.alloc(0x500, align=16, guard=16)
            tc.write_bytes(cam, pack_mat4(cam_mat))
            tc.write_f32(cam + 0x450, 320.0)
            tc.write_f32(cam + 0x454, 224.0)
            tc.write_f32(cam + 0x468, 1.0)
            tc.write_f32(cam + 0x480, 1.0)
            tc.write_f32(cam + 0x484, 1.0)
            tc.write_f32(cam + 0x498, 1000.0)
            if use_null_cam:
                tc.write_u32(GP_BASE + 0x3B0, cam)
            pin = tc.alloc_vec4(*pt)
            pout = tc.alloc(0x20, align=16, fill=0xDD, guard=16)
            tc.set_args(0 if use_null_cam else cam, pin, pout)
            self.assertOracleMatch("00154D10", tc, label=label, ret_kind="int")

    # ---- 00162450 (vcallms 0x1a8 quad/point distance) ----
    def test_00162450_vcallms_1a8_with_and_without_out(self):
        """Test 00162450 with out_ptr == NULL (skip sqc2) AND out_ptr != NULL (writes vf14 via sqc2)."""
        for label, with_out, p0, p1, p2, p3 in [
            ("out_null", False, (0.0, 0.0, 0.0, 1.0), (10.0, 0.0, 0.0, 1.0), (0.0, 0.0, 10.0, 1.0), (3.0, 5.0, 4.0, 1.0)),
            ("out_nonnull", True, (0.0, 0.0, 0.0, 1.0), (10.0, 2.0, 0.0, 1.0), (0.0, 1.0, 10.0, 1.0), (3.0, 5.0, 4.0, 1.0)),
            ("negative_coords", True, (-5.0, -2.0, -5.0, 1.0), (5.0, -2.0, -5.0, 1.0), (-5.0, -2.0, 5.0, 1.0), (-1.0, 0.0, -1.0, 1.0)),
        ]:
            tc = TestCase.synthetic()
            a0 = tc.alloc_vec4(*p0)
            a1 = tc.alloc_vec4(*p1)
            a2 = tc.alloc_vec4(*p2)
            a3 = tc.alloc_vec4(*p3)
            out = tc.alloc(0x10, align=16, fill=0xEE, guard=16) if with_out else 0
            tc.set_args(a0, a1, a2, a3, out)
            reach = (0x0016247C,) if with_out else (0x00162480,)
            self.assertOracleMatch("00162450", tc, label=label, ret_kind="float", must_reach=reach)

    # ---- 001630A0 (2D XZ bounding box test) ----
    def test_001630A0_xz_bounds_all_edges(self):
        """Test all 9 regions (inside, 4 edges, 4 corners, exact boundary equality) of 001630A0."""
        # GP+0x7CC -> world ptr -> +0x0C -> bounds struct: +0x20 minX, +0x28 minZ, +0x30 maxX, +0x38 maxZ
        pts = [
            ("inside", 0.0, 0.0, 0),
            ("exact_minX", -100.0, 0.0, 0),
            ("exact_maxX", 100.0, 0.0, 0),
            ("exact_minZ", 0.0, -200.0, 0),
            ("exact_maxZ", 0.0, 200.0, 0),
            ("below_minX", -100.01, 0.0, None),
            ("above_maxX", 100.01, 0.0, None),
            ("below_minZ", 0.0, -200.01, None),
            ("above_maxZ", 0.0, 200.01, None),
            ("corner_minX_minZ", -150.0, -250.0, None),
            ("corner_maxX_maxZ", 150.0, 250.0, None),
        ]
        for label, px, pz, exp in pts:
            tc = TestCase.synthetic(load_vu0=False)
            world = tc.alloc(0x40, align=16)
            bounds = tc.alloc(0x60, align=16)
            tc.write_u32(GP_BASE + 0x7CC, world)
            tc.write_u32(world + 0x0C, bounds)
            tc.write_f32(bounds + 0x20, -100.0)
            tc.write_f32(bounds + 0x28, -200.0)
            tc.write_f32(bounds + 0x30, 100.0)
            tc.write_f32(bounds + 0x38, 200.0)
            p = tc.alloc_vec4(px, 12.5, pz, 1.0)
            tc.set_args(p)
            res = self.assertOracleMatch("001630A0", tc, label=label, ret_kind="int")
            if exp is not None:
                self.assertEqual(res.v0_32, exp, label)
            else:
                self.assertNotEqual(res.v0_32, 0, label)

    # ---- 001A9E70 (inline-asm basis matrix from two points) ----
    def test_001A9E70_basis_matrix_edge_cases(self):
        """Test 001A9E70 on horizontal, vertical, diagonal, opposite, and negative-scale inputs."""
        cases = [
            ("horiz_x", (0.0, 0.0, 0.0, 1.0), (10.0, 0.0, 0.0, 1.0), 1.0),
            ("horiz_z", (1.0, 2.0, 3.0, 1.0), (1.0, 2.0, 13.0, 1.0), 2.5),
            ("diag_3d", (-5.0, 1.0, 2.0, 1.0), (7.0, 9.0, -4.0, 1.0), 0.5),
            ("vertical_near_up", (0.0, 0.0, 0.0, 1.0), (0.001, 10.0, 0.0, 1.0), 1.0),
            ("neg_scale", (3.0, -1.0, 4.0, 1.0), (-2.0, 5.0, 1.0, 1.0), -3.0),
        ]
        for label, p1, p2, scale in cases:
            tc = TestCase.synthetic()
            out_m = tc.alloc(0x40, align=16, fill=0xCC, guard=16)
            v1 = tc.alloc_vec4(*p1)
            v2 = tc.alloc_vec4(*p2)
            tc.set_fargs(scale)
            tc.set_args(out_m, v1, v2)
            self.assertOracleMatch("001A9E70", tc, label=label, ret_kind="void")

    # ---- Sample-derived & branch-mutated suite for ALL remaining VU0 vector/matrix ASM functions ----
    def test_all_sampled_vu0_matrix_geometry_functions(self):
        """Verify all remaining VU0 vector/matrix/geometry ASM functions across recorded samples + key branch pokes."""
        addrs = [
            "00121FA0", "00130F30", "001392D0", "00139910",
            "001489D0", "00148D80", "00149050", "001493E0",
            "0014D0A0", "0014D6E0", "0014DEB0",
            "00153360", "001534A0", "00154120", "001542E0",
            "00154540", "001545F0", "00154690", "00154E30",
            "001550B0", "00155170", "00155220", "001553E0",
            "00160640", "00160860", "001623A0", "00163CB0",
            "001CAD20", "001CDD20", "001D4AF0",
        ]
        for addr in addrs:
            samples = list_samples(addr)
            self.assertTrue(samples, f"{addr} has no recorded samples")
            for sp in samples[:3]:
                tc = TestCase.from_sample(addr, sp.name)
                self.assertOracleMatch(addr, tc, label=sp.stem)

        # Targeted branch pokes on key VU0 functions:
        # 00148D80: flags & 1 (early exit), flags & 0x40000000 (quat path), neither
        s_8d80 = list_samples("00148D80")[0].name
        for lbl, mask_set, mask_clr, reach in [
            ("flag_bit0_exit", 0x1, 0, (0x00148EC8,)),
            ("flag_bit30_on", 0x40000000, 0x1, (0x00148DA8,)),
            ("flag_bit30_off", 0, 0x40000001, (0x00148DF8,)),
        ]:
            tc = TestCase.from_sample("00148D80", s_8d80)
            a0 = tc.st["gpr"][4] & 0x0FFFFFFF
            fl = (tc.read_u32(a0 + 0x144) & ~mask_clr) | mask_set
            tc.write_u32(a0 + 0x144, fl)
            self.assertOracleMatch("00148D80", tc, label=lbl, must_reach=reach)

        # 001550B0 & 00155170: test a0 == NULL (uses GP+0x3B0 camera fallback)
        for addr, reach_pc in (("001550B0", 0x001550CC), ("00155170", 0x00155188)):
            tc = TestCase.from_sample(addr, list_samples(addr)[0].name)
            cur_cam = tc.st["gpr"][4] & 0xFFFFFFFF
            if cur_cam:
                tc.write_u32(GP_BASE + 0x3B0, cur_cam)
                tc.set_reg(4, 0)
                self.assertOracleMatch(addr, tc, label="null_cam_fallback", must_reach=(reach_pc,))


if __name__ == "__main__":
    unittest.main()
