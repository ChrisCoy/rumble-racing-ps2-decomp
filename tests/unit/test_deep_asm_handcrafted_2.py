"""Second batch of hand-crafted deep branch-targeting unit tests for large <80% ASM functions.

Targets the largest remaining reachable uncovered blocks across:
- 00120E60 (heap allocator: modes 0, 1, 2, 4, 99, alignment<2, size==0, slot exhaustion, fallbacks)
- 001378D0 (car driving/stunt physics: all gear/input/steering/upright/airborne/stunt branches)
- 00183C10 (frontend screen dispatcher: all 21 screen IDs, transitions, popups, attract timeout, pad warnings, music fades)
- 001A8BD0 (shockwave/explosion: dust ring, car/prop blast loop across dist/mass tiers, flat & terrain rings)
- 00170A70 (tornado/twister: fadeout, fade-in, wander clamps, car/prop suction loop)
- 001573D0 (camera/vehicle terrain raycast: cnt!=0, NULL tinfo/target, dist>4.6875, i=0/1/2, push_out, 16-step recovery)
- 00161DC0 (static scene LOD: all 4 LOD buckets, visited_mask, frustum res 0/2/3, deferred slots i<2 & i>=2)
- 00132970 & 00133980 (particle context active items: subFlags 0x80/0x1000/0x200/0x100/0, sound table, vtables)
- 0016C3A0 (RR_HandleCact: full aRSL resource-table resolution path)
"""
from __future__ import annotations

import struct
import unittest

from tests.oracle import (
    GP_BASE,
    OracleTestCase,
    TestCase,
    f32_bits,
    identity_mat4,
    list_samples,
    pack_vec4,
)


def _stub_void(tc: TestCase, addr: int) -> None:
    tc.write_u32(addr, 0x03E00008)      # jr $ra
    tc.write_u32(addr + 4, 0x00000000)  # nop


def _stub_ret(tc: TestCase, addr: int, val: int) -> None:
    tc.write_u32(addr, 0x03E00008)                  # jr $ra
    tc.write_u32(addr + 4, 0x24020000 | (val & 0xFFFF))  # addiu $v0, $zero, val


def _stub_ret_u32(tc: TestCase, addr: int, val: int) -> None:
    hi = (val >> 16) & 0xFFFF
    lo = val & 0xFFFF
    tc.write_u32(addr, 0x3C020000 | hi)      # lui $v0, hi
    tc.write_u32(addr + 4, 0x03E00008)       # jr $ra
    tc.write_u32(addr + 8, 0x34420000 | lo)  # ori $v0, $v0, lo


class TestDeepAsmHandcrafted2(OracleTestCase):
    # ---- 00120E60: heap allocator (inline ASM, previously 44.9%) ----
    def test_00120E60_heap_alloc_all_modes_and_fallbacks(self):
        """Exercise size==0, align<2, modes 0/1/2/4/99, exact slot exhaustion, alignment rounding, and fallbacks."""
        def setup_heap(tc: TestCase, slots: list[tuple[int, int]], d8a8: int = 0):
            tbl = tc.alloc(0x80, align=16, guard=16)
            for i, (lo, hi) in enumerate(slots):
                tc.write_u32(tbl + i * 8, lo)
                tc.write_u32(tbl + i * 8 + 4, hi)
            tc.write_u32(GP_BASE - 0x2750, tbl)
            tc.write_s32(GP_BASE - 0x2754, len(slots) * 2)
            tc.write_s32(GP_BASE - 0x2758, d8a8)
            return tbl

        # 1. size == 0 -> returns 0 immediately
        tc0 = TestCase.synthetic(load_vu0=False)
        tc0.set_args(0, 1, 0)
        self.assertOracleMatch("00120E60", tc0, label="size_zero", ret_kind="int", expect_v0=0)

        # 2. unknown mode=99 -> returns 0
        tc99 = TestCase.synthetic(load_vu0=False)
        tc99.set_args(32, 99, 16)
        self.assertOracleMatch("00120E60", tc99, label="invalid_mode_99", ret_kind="int", expect_v0=0)

        # 3. mode 1 & mode 4: normal alloc (unaligned rem!=0, align<2 -> 0x10), exact slot exhaustion (d8ac>=4, d8a8>=idx+2)
        for label, mode, sz, align, exact_exhaust, d8a8 in [
            ("mode1_unaligned_align1", 1, 17, 1, False, 0),
            ("mode4_aligned_exhaust", 4, 32, 16, True, 4),
            ("mode2_normal_unaligned", 2, 19, 32, False, 0),
            ("mode2_exact_exhaust", 2, 32, 16, True, 0),
        ]:
            tc = TestCase.synthetic(load_vu0=False)
            b0 = tc.alloc(0x200, align=64)
            b1 = tc.alloc(0x200, align=64)
            if exact_exhaust:
                # aligned_size = 32 + 16 + 7 = 55 -> rounded to 56 (0x38)
                setup_heap(tc, [(b0, b0 + 0x38), (b1, b1 + 0x200)], d8a8=d8a8)
            else:
                setup_heap(tc, [(b0 + 3, b0 + 0x183), (b1, b1 + 0x200)], d8a8=d8a8)
            tc.set_args(sz, mode, align)
            self.assertOracleMatch("00120E60", tc, label=label, ret_kind="int")

        # 4. Fallback paths: mode 1 miss -> mode 0; mode 2 miss -> mode 0; mode 0 miss -> mode 2 -> hit!
        for label, mode, m0_ret in [
            ("mode1_fallback_mode0", 1, 0x01C50000),
            ("mode2_fallback_mode0", 2, 0x01C50000),
            ("mode0_hit", 0, 0x01C50000),
            ("mode0_miss_fallback_mode2", 0, 0),
        ]:
            tc = TestCase.synthetic(load_vu0=False)
            b0 = tc.alloc(0x200, align=64)
            # For mode 1/2 fallback, give empty/tiny heap so 120CE0/120C40 return -1; for mode 0 miss, give valid heap for mode 2!
            if mode == 0 and m0_ret == 0:
                setup_heap(tc, [(b0, b0 + 0x200)])
            else:
                setup_heap(tc, [(b0, b0 + 4)])
            _stub_ret_u32(tc, 0x001201F0, m0_ret)
            tc.set_args(32, mode, 16)
            self.assertOracleMatch("00120E60", tc, label=label, ret_kind="int")

    # ---- 001378D0: car driving + upright torque + airborne stunt physics (inline ASM, 1661 insns) ----
    def test_001378D0_all_driving_upright_and_airborne_branches(self):
        """Systematically cover speed/gear/steering/upright-torque/airborne-stunt/self-righting branches of 001378D0."""
        s0 = list_samples("001378D0")[0].name

        def make_tc():
            tc = TestCase.from_sample("001378D0", s0, ensure_vu0=True)
            # Stub external callees whose sparse pages may not be in s000
            _stub_void(tc, 0x001361F0)
            return tc

        # A. Ground driving: transmission modes (19C&1 = 0/1), input bits (34 = 1/2/4/8/0x10), speed regimes, steering signs, 9F4&0x80
        ground_cases = [
            ("g_auto0_brk_rev_slow", 1.0, 0, 0x01 | 0x02 | 0x08 | 0x10, 0x0F, 0.5, 0, -1, 0x80, 2.0, 0.2, 0.5),
            ("g_auto0_handbrk_mid", 6.0, 0, 0x01 | 0x04 | 0x08, 0x0C, -0.5, 1, 1, 0x80, 0.5, -0.2, -0.5),
            ("g_auto0_coast_fast", 12.0, 0, 0x00, 0x0F, 0.0, 0, 0, 0x80, 0.0, 0.3, 0.0),
            ("g_auto1_no8_brk4_fwd", 6.5, 1, 0x01 | 0x04, 0x0F, 1.0, 0, 1, 0, 0.0, -0.3, 0.5),
            ("g_auto1_no8_brk4_stop", 2.0, 1, 0x04, 0x0F, 0.1, 0, 1, 0, 0.0, 0.3, 0.0),
            ("g_auto1_no8_brk2", 2.0, 1, 0x02, 0x0F, 0.1, 1, 1, 0, 0.0, -0.3, 0.0),
            ("g_auto1_gas8_rev_fast", 12.0, 1, 0x08, 0x0F, -1.0, 0, 1, 0, 0.0, 0.2, 0.5),
            ("g_auto1_gas8_fwd_gear", 12.0, 1, 0x08 | 0x02, 0x0F, 0.5, 1, 0, 0, 0.0, 0.2, -0.5),
            ("g_auto1_gas8_air", 12.0, 1, 0x08, 0x00, 0.5, 0, 1, 0, 0.0, 0.2, 0.0),
        ]
        for lbl, spd, c19c, b34, w6b0, vz, c74, gear, f9f4, b14, cur6c, steer38 in ground_cases:
            tc = make_tc()
            car = tc.st["gpr"][4] & 0x0FFFFFFF
            sub_c = tc.read_u32(car + 0x0C) & 0x0FFFFFFF
            tc.set_fargs(spd, 0.016666668)
            tc.write_u32(car + 0x19C, c19c)
            tc.write_u8(car + 0x34, b34)
            tc.write_u8(car + 0x6B0, w6b0)
            tc.write_f32(sub_c + 0x78, vz)
            tc.write_s32(car + 0x74, c74)
            tc.write_s8(car + 0x150, gear)
            tc.write_u32(car + 0x9F4, f9f4)
            tc.write_f32(car + 0xB14, b14)
            tc.write_f32(car + 0x6C, cur6c)
            tc.write_f32(car + 0x38, steer38)
            tc.write_s32(GP_BASE + 0xBC8, 0x1000)  # > 0xE10
            tc.write_s32(GP_BASE - 0x7CC, 0)
            self.assertOracleMatch("001378D0", tc, label=lbl)

        # B. Upright torque (9F4 & 2) + auto-upright timer (1C & 0x80000 / 0x8000000)
        upright_cases = [
            # (label, c1c, a58, f9f4, a10, dot_mode, spd154, v60_mag)
            ("up_8000000_force", 0x08000000, 0.0, 0, 0.5, "norm", 0.1, 0.1),
            ("up_a58_ge_1", 0x00080000, 0.99, 0, 0.5, "norm", 0.1, 0.1),
            ("up_a58_mid_track_align", 0x00080000, 0.6, 0, 0.5, "norm", 0.1, 0.1),
            ("up_clear_a10_ge_09", 0, 0.0, 2, 0.95, "norm", 0.1, 0.1),
            ("up_absdot_gt09_slow_pos", 0, 0.0, 2, 0.2, "gt09_pos", 0.1, 0.1),
            ("up_absdot_gt09_slow_neg", 0, 0.0, 2, 0.2, "gt09_neg", 0.1, 0.1),
            ("up_absdot_gt09_fast", 0, 0.0, 2, 0.2, "gt09_pos", 5.0, 3.0),
            ("up_absdot_le09_len_gt125_pos", 0, 0.0, 2, 0.2, "mid_pos", 5.0, 3.0),
            ("up_absdot_le09_len_gt125_neg", 0, 0.0, 2, 0.2, "mid_neg", 5.0, -3.0),
            ("up_absdot_le09_len_le125_dpos", 0, 0.0, 2, 0.2, "small_dpos", 0.2, 0.1),
            ("up_absdot_le09_len_le125_dneg", 0, 0.0, 2, 0.2, "small_dneg", 0.2, 0.1),
        ]
        for lbl, c1c, a58, f9f4, a10, dmode, spd154, v60x in upright_cases:
            tc = make_tc()
            car = tc.st["gpr"][4] & 0x0FFFFFFF
            sub_c = tc.read_u32(car + 0x0C) & 0x0FFFFFFF
            sub_10 = tc.read_u32(car + 0x10) & 0x0FFFFFFF
            tc.write_u32(car + 0x1C, c1c)
            tc.write_f32(car + 0xA44, 0.0)
            tc.write_f32(car + 0xA58, a58)
            tc.write_u32(car + 0x9F4, f9f4)
            tc.write_f32(car + 0xA10, a10)
            tc.write_f32(car + 0xA40, 1.0)
            tc.write_f32(sub_c + 0x154, spd154)
            tc.write_bytes(sub_10 + 0x120, pack_vec4(0.0, 1.0, 0.0, 0.0))
            tc.write_bytes(sub_c + 0x60, pack_vec4(v60x, 0.0, 0.0, 0.0))
            if dmode == "gt09_pos":
                tc.write_bytes(sub_c + 0xC0, pack_vec4(0.0, 0.98, 0.2, 0.0))
            elif dmode == "gt09_neg":
                tc.write_bytes(sub_c + 0xC0, pack_vec4(0.0, -0.98, 0.2, 0.0))
            elif dmode in ("mid_pos", "mid_neg"):
                tc.write_bytes(sub_c + 0xC0, pack_vec4(0.0, 0.5, 0.866, 0.0))
            elif dmode == "small_dpos":
                tc.write_bytes(sub_c + 0xB0, pack_vec4(1.0, 0.0, 0.0, 0.0))
                tc.write_bytes(sub_c + 0xC0, pack_vec4(0.0, 0.4, 0.9, 0.0))
            elif dmode == "small_dneg":
                tc.write_bytes(sub_c + 0xB0, pack_vec4(-1.0, 0.0, 0.0, 0.0))
                tc.write_bytes(sub_c + 0xC0, pack_vec4(0.0, 0.4, 0.9, 0.0))
            # For track-align path: provide synthetic spline array at GP+0x1050 and stub 00175000 & 0017D8C0
            if lbl == "up_a58_mid_track_align":
                spline = tc.alloc(0x80, align=16)
                tc.write_bytes(spline + 0x04, struct.pack("<3f", 0.0, 0.0, 0.0))
                tc.write_bytes(spline + 0x24, struct.pack("<3f", 0.0, 0.0, -10.0))  # negative d_fwd branch!
                tc.write_u32(GP_BASE + 0x1050, spline)
                tc.write_bytes(sub_c + 0xC0, pack_vec4(0.0, 0.2, 0.98, 0.0))
                _stub_ret(tc, 0x00175000, 0)
                _stub_ret(tc, 0x0017D8C0, 1)
            self.assertOracleMatch("001378D0", tc, label=lbl)

        # C. Airborne stunts & self-righting (6B0 == 0)
        air_cases = [
            # (label, a17, a15, a14, a18, b34, v60, c0_vec, b4, f9f4, spd154)
            ("air_diag_stunt_dot_lt08", 1, 1, 1, 600, 0, (4.0, 0.0, 0.0), (0.0, 0.0, 1.0), 0.5, 0, 8.0),
            ("air_diag_stunt_dot_ge08", 1, -1, -1, 2000, 0, (0.0, 0.0, 4.0), (1.0, 0.0, 0.0), 0.5, 0, 8.0),
            ("air_yaw_spin_b34_1", 0, 0, 0, 0, 1, (2.0, 0.0, 0.0), (0.0, 0.0, 1.0), 0.5, 0, 2.0),
            ("air_selfright_inverted", 0, 0, 0, 0, 0, (2.0, 0.0, 0.0), (0.0, 0.0, 1.0), -0.95, 0x800, 8.0),
            ("air_selfright_tilted", 0, 0, 0, 0, 0, (2.0, 0.0, 0.0), (0.0, 0.0, 1.0), 0.5, 0, 8.0),
            ("air_selfright_level_damp", 0, 0, 0, 0, 0, (2.0, 0.0, 0.0), (0.0, 0.0, 1.0), 0.95, 0, 8.0),
        ]
        for lbl, a17, a15, a14, a18, b34, v60, c0v, b4, f9f4, spd154 in air_cases:
            tc = make_tc()
            car = tc.st["gpr"][4] & 0x0FFFFFFF
            sub_c = tc.read_u32(car + 0x0C) & 0x0FFFFFFF
            tc.write_u8(car + 0x6B0, 0)
            tc.write_f32(car + 0x8EC, 0.5)
            tc.write_f32(car + 0xA0C, 1.0)
            tc.write_f32(car + 0x91C, 0.0)
            tc.write_u32(car + 0x1C, 0)
            tc.write_s8(car + 0xA17, a17)
            tc.write_s8(car + 0xA15, a15)
            tc.write_s8(car + 0xA14, a14)
            tc.write_s32(car + 0xA18, a18)
            tc.write_u8(car + 0x34, b34)
            tc.write_f32(car + 0x38, 0.5)
            tc.write_u32(car + 0x9F4, f9f4)
            tc.write_f32(sub_c + 0x154, spd154)
            tc.write_bytes(sub_c + 0x60, pack_vec4(v60[0], v60[1], v60[2], 0.0))
            tc.write_bytes(sub_c + 0xC0, pack_vec4(c0v[0], c0v[1], c0v[2], 0.0))
            tc.write_f32(sub_c + 0xB4, b4)
            tc.write_bytes(sub_c + 0x80, pack_vec4(0.5, 0.2, -0.3, 0.0))
            self.assertOracleMatch("001378D0", tc, label=lbl)

    # ---- 00183C10: frontend screen dispatcher (naked ASM, 913 insns, previously 59.6%) ----
    def test_00183C10_all_21_screens_transitions_popups_and_fades(self):
        """Stub screen handlers & exercise ALL 21 screen IDs, transitions, popups, attract timeout, pad warnings, and music/alpha fades."""
        s0 = list_samples("00183C10")[0].name
        screen_handlers = [
            0x0019BA80, 0x001AC510, 0x0019B7D0, 0x0019AE10, 0x0019A3A0,
            0x00199360, 0x001971E0, 0x00197E60, 0x001948B0, 0x00191A80,
            0x00190D00, 0x001901C0, 0x0018FA40, 0x0018E540, 0x0018DA30,
            0x0018B3B0, 0x0018ADD0, 0x0018A700, 0x0018A360, 0x00189D50,
            0x001898F0, 0x0019FBB0, 0x00188ED0, 0x00189190, 0x001AB7D0,
            0x001877D0, 0x0012B700, 0x001AC6B0, 0x00170370, 0x0012C340,
            0x001A1CF0, 0x001A3C90,
        ]

        def make_tc():
            tc = TestCase.from_sample("00183C10", s0)
            for fn_a in screen_handlers:
                _stub_void(tc, fn_a)
            return tc

        # 1. All 21 screen IDs
        all_states = [
            100, 200, 300, 400, 500, 600, 700, 800, 900, 1000,
            0x44C, 0x4B0, 0x514, 0x578, 0x5DC, 0x640, 0x6A4, 0x708, 0x76C, 0x7B6, 2000,
        ]
        for st_id in all_states:
            tc = make_tc()
            base = tc.read_u32(GP_BASE + 0x120C) & 0x0FFFFFFF
            tc.write_bytes(base + 0, struct.pack("<hhh", st_id, 100, -1))
            tc.write_u8(base + 0x22, 1 if st_id == 0x7B6 else 0)
            tc.write_bytes(GP_BASE + 0x1304, struct.pack("<h", 0))
            self.assertOracleMatch("00183C10", tc, label=f"screen_{st_id}", ret_kind="void")

        # 2. Transitions, fade-in/out, popups (res=0/1/-1), attract timeout, pad warnings (P1/P2), music fades
        scenarios = [
            "trans_neg_finish", "trans_pop_back", "trans_push_new", "trans_clear_end",
            "popup_res0", "popup_res1_screen100", "popup_res_neg1_6a4",
            "attract_lt4", "attract_ge4",
            "pad_warn_2p_low", "pad_warn_2p_hi",
            "music_fade_in_done", "music_fade_out_stop",
            "fade_alpha_neg", "fade_alpha_pos_clamped",
        ]
        for sc in scenarios:
            tc = make_tc()
            base = tc.read_u32(GP_BASE + 0x120C) & 0x0FFFFFFF
            tc.write_bytes(base + 0, struct.pack("<hhh", 100, 200, -1))
            tc.write_s32(GP_BASE + 0xBC4, 16)
            tc.write_bytes(GP_BASE + 0x1304, struct.pack("<h", 0))
            tc.write_s32(GP_BASE + 0x1300, 0)
            tc.write_bytes(0x0022871E, struct.pack("<h", 0))  # D_0022871E
            tc.write_s32(base + 0x18, 0)                      # *(s32*)(base + 0x0C) (s16* + 0x0C = +0x18!)
            tc.write_u8(base + 0x22, 0)
            if sc == "trans_neg_finish":
                tc.write_bytes(GP_BASE + 0x1304, struct.pack("<h", -1))
                tc.write_s32(GP_BASE + 0x1300, 0xF8)
                tc.write_u8(base + 8, 1); tc.write_u8(base + 9, 0); tc.write_u8(base + 12, 1)
                tc.write_bytes(base + 10, struct.pack("<h", 10))
                tc.write_bytes(base + 0xD0, struct.pack("<h", 0))
            elif sc == "trans_pop_back":
                tc.write_bytes(GP_BASE + 0x1304, struct.pack("<h", 1))
                tc.write_s32(GP_BASE + 0x1300, 0x100)
                tc.write_bytes(base + 4, struct.pack("<h", 0))
            elif sc == "trans_push_new":
                tc.write_bytes(GP_BASE + 0x1304, struct.pack("<h", 1))
                tc.write_s32(GP_BASE + 0x1300, 0x100)
                tc.write_bytes(base + 4, struct.pack("<h", 300))
            elif sc == "trans_clear_end":
                tc.write_bytes(GP_BASE + 0x1304, struct.pack("<h", 1))
                tc.write_s32(GP_BASE + 0x1300, 0x100)
                tc.write_bytes(base + 4, struct.pack("<h", -1))
            elif sc == "popup_res0":
                tc.write_bytes(0x0022871E, struct.pack("<h", 1))
                tc.write_u8(0x00228720, 0)
                tc.write_u8(base + 6, 1); tc.write_u8(base + 7, 1)
                _stub_ret(tc, 0x001A2240, 0)
            elif sc == "popup_res1_screen100":
                tc.write_bytes(0x0022871E, struct.pack("<h", 1))
                tc.write_u8(0x00228720, 0)
                _stub_ret(tc, 0x001A2240, 1)
            elif sc == "popup_res_neg1_6a4":
                tc.write_bytes(base + 0, struct.pack("<hhh", 0x6A4, 100, 100))
                tc.write_bytes(0x0022871E, struct.pack("<h", 2))
                _stub_ret(tc, 0x001A2240, -1)
            elif sc == "attract_lt4":
                tc.write_s32(base + 0x18, 0x9000)
                tc.write_u8(0x00228721, 0)
            elif sc == "attract_ge4":
                tc.write_s32(base + 0x18, 0x9000)
                tc.write_u8(0x00228721, 3)
            elif sc == "pad_warn_2p_low":
                tc.write_bytes(base + 0, struct.pack("<hhh", 300, 100, -1))
                tc.write_u8(0x0022871A, 2)
                _stub_ret(tc, 0x00123160, -1)
            elif sc == "pad_warn_2p_hi":
                tc.write_bytes(base + 0, struct.pack("<hhh", 0x514, 100, -1))
                tc.write_u8(0x0022871A, 2)
                _stub_ret(tc, 0x00123160, 1)
            elif sc == "music_fade_in_done":
                tc.write_u8(base + 0x22, 1)
                tc.write_bytes(base + 0x20, struct.pack("<h", 0x77))
                tc.write_u8(0x0022A03E, 100)
            elif sc == "music_fade_out_stop":
                tc.write_u8(base + 0x22, 2)
                tc.write_bytes(base + 0x20, struct.pack("<h", 1))
                tc.write_u8(0x0022A03E, 100)
                _stub_ret(tc, 0x00126660, 1)
            elif sc == "fade_alpha_neg":
                tc.write_bytes(GP_BASE + 0x1304, struct.pack("<h", -1))
                tc.write_s32(GP_BASE + 0x1300, 0x40)
            elif sc == "fade_alpha_pos_clamped":
                tc.write_bytes(GP_BASE + 0x1304, struct.pack("<h", 1))
                tc.write_s32(GP_BASE + 0x1300, 0x200)
                tc.write_bytes(base + 4, struct.pack("<h", 200))
                tc.write_bytes(base + 0, struct.pack("<h", 300))
            self.assertOracleMatch("00183C10", tc, label=sc, ret_kind="void")

    # ---- 001A8BD0: shockwave/explosion ring (naked ASM, 687 insns, previously 49.0%) ----
    def test_001A8BD0_shockwave_dust_entities_and_rings(self):
        """Cover dust particle spawn, car/prop blast physics (dist/mass/intensity tiers), radius expiry, & flat/terrain rings."""
        s0 = list_samples("001A8BD0")[0].name
        for label, flags, radius, max_rad, intensity, with_ents in [
            ("dust_entities_terrain_ring", 0x4000000A, 2.0, 20.0, 2.0, True),
            ("flat_ring_low_intensity", 0x00000000, 2.0, 20.0, 0.2, True),
            ("expired_radius", 0x00000000, 25.0, 20.0, 0.0, False),
        ]:
            tc = TestCase.from_sample("001A8BD0", s0, ensure_vu0=True)
            obj = tc.st["gpr"][4] & 0x0FFFFFFF
            _stub_void(tc, 0x00130510)
            tc.write_u32(obj + 0x04, flags)
            tc.write_f32(obj + 0x60, 2.0)
            tc.write_f32(obj + 0x64, radius)
            tc.write_f32(obj + 0x68, 1.0)
            tc.write_f32(obj + 0x6C, 2.0)
            tc.write_f32(obj + 0x98, max_rad)
            tc.write_f32(obj + 0x200, intensity)
            tc.write_u32(obj + 0x1E8, 0x01C10000)
            tc.write_f32(obj + 0x1EC, 0.001)
            tc.write_f32(obj + 0x1F0, 0.1)
            tc.write_f32(obj + 0x1F4, 0.5)
            # Clear 40 cached poly pointers at obj+0x148..0x1E7 and stub 00162670 to set *a0 = 1 & return 1.0f
            tc.write_bytes(obj + 0x148, bytes(40 * 4))
            tc.write_u32(0x00162670, 0x24080001)  # addiu $t0, $zero, 1
            tc.write_u32(0x00162674, 0xAC880000)  # sw $t0, 0($a0)
            tc.write_u32(0x00162678, 0x3C083F80)  # lui $t0, 0x3F80 (1.0f)
            tc.write_u32(0x0016267C, 0x03E00008)  # jr $ra
            tc.write_u32(0x00162680, 0x44880000)  # mtc1 $t0, $f0
            # Allocate synthetic ring vertex buffer (40 * 3 * 16 = 0x780 bytes)
            vbuf = tc.alloc(0x800, align=16, guard=16)
            tc.write_u32(obj + 0x9C, vbuf)
            tc.write_bytes(obj + 0x40, pack_vec4(10.0, 1.0, 10.0, 1.0))

            if with_ents:
                # Build 4 linked entities: 3 cars (close light, mid med, mid heavy) + 1 prop (stateC6=2)
                cb_stub = tc.alloc(16, align=16)
                _stub_void(tc, cb_stub)
                ents = []
                for idx, (ex, ey, ez, mass, is_prop) in enumerate([
                    (10.05, 1.0, 10.0, 500.0, False),   # dist < 0.1875, ratio > 2.0
                    (11.5, 1.0, 10.0, 1200.0, False),   # dist >= 0.1875, 1.0 < ratio <= 2.0
                    (11.5, 1.0, 10.0, 2000.0, False),   # dist >= 0.1875, mass >= 1541
                    (11.0, 1.0, 10.0, 0.0, True),       # prop (subEnt == 0, C6 == 2)
                ]):
                    e = tc.alloc(0x120, align=16)
                    tc.write_bytes(e + 0xC0, struct.pack("<H", 5000 + idx))
                    tc.write_u8(e + 0xC8, 99)
                    tc.write_u8(e + 0xC6, 2 if is_prop else 1)
                    tc.write_u32(e + 0xF0, 0)
                    tc.write_u32(e + 0xD4, 0)
                    tc.write_s32(e + 0xFC, 0)
                    tc.write_u32(e + 0xAC, cb_stub)
                    if is_prop:
                        tc.write_bytes(e + 0x40, pack_vec4(ex, ey, ez, 1.0))
                        tc.write_f32(e + 0x74, 2.0)
                        tc.write_u32(e + 0xA8, 0)
                    else:
                        sub = tc.alloc(0xA40, align=16)
                        core = tc.alloc(0x180, align=16)
                        s10 = tc.alloc(0x1C0, align=16)
                        tc.write_u32(e + 0xA8, sub)
                        tc.write_u32(sub + 0x0C, core)
                        tc.write_u32(sub + 0x10, s10)
                        tc.write_bytes(core + 0xA0, pack_vec4(1.0, 0.0, 0.0, 0.0))
                        tc.write_bytes(core + 0xD0, pack_vec4(ex, ey, ez, 1.0))
                        tc.write_f32(core + 0x164, mass)
                        tc.write_f32(s10 + 0x1A8, 2.0)
                    ents.append(e)
                for i in range(len(ents) - 1):
                    tc.write_u32(ents[i] + 0xA0, ents[i + 1])
                _stub_ret_u32(tc, 0x0016BCC0, ents[0])
            else:
                _stub_ret_u32(tc, 0x0016BCC0, 0)

            self.assertOracleMatch("001A8BD0", tc, label=label, max_insns=1_000_000)

    # ---- 00170A70: tornado/twister update (naked ASM, 884 insns, previously 55.8%) ----
    def test_00170A70_tornado_fade_wander_and_suction(self):
        """Cover fadeout (flags 0x40000000), fade-in (timerE0), wander clamps, and car/prop suction in 00170A70."""
        s0 = list_samples("00170A70")[0].name
        for label, flags, t68, te0, pitch, roll, with_ents in [
            ("fadeout_active", 0x40000003, 1.5, 0.0, 0.7, 0.7, False),
            ("fadeout_done_kill", 0x40000000, 0.005, 0.0, 0.0, 0.0, False),
            ("fadein_done_and_suction", 0x00000003, 2.0, 0.005, -0.7, -0.7, True),
            ("fadein_active_clamp_vel", 0x00000002, 2.0, 2.0, 0.7, -0.7, False),
        ]:
            tc = TestCase.from_sample("00170A70", s0, ensure_vu0=True)
            obj = tc.st["gpr"][4] & 0x0FFFFFFF
            _stub_void(tc, 0x001709C0)
            _stub_void(tc, 0x00125200)
            _stub_ret(tc, 0x00125B50, 1)
            sub54 = tc.alloc(0xA0, align=16)
            sub58 = tc.alloc(0xA0, align=16)
            sub5c = tc.alloc(0xA0, align=16)
            sub60 = tc.alloc(0xA0, align=16)
            tc.write_u32(obj + 0x00, flags)
            tc.write_u32(obj + 0x54, sub54)
            tc.write_u32(obj + 0x58, sub58)
            tc.write_u32(obj + 0x5C, sub5c)
            tc.write_u32(obj + 0x60, sub60)
            tc.write_f32(obj + 0x68, t68)
            tc.write_f32(obj + 0x78, 1.0)  # maxSpeed
            tc.write_f32(obj + 0x7C, 0.0)
            tc.write_bytes(obj + 0xA0, pack_vec4(2.0, 0.0, 2.0, 0.0))  # > maxSpeed
            tc.write_bytes(obj + 0xC0, pack_vec4(2.0, 0.0, 2.0, 0.0))  # > 1.25
            tc.write_f32(obj + 0xD0, roll)
            tc.write_f32(obj + 0xD4, pitch)
            tc.write_f32(obj + 0xD8, 1.0 if pitch > 0 else -1.0)
            tc.write_f32(obj + 0xE0, te0)
            tc.write_f32(GP_BASE + 0xFF4, 0.49)  # D_001ED1F4 wraps > 0.5
            if with_ents:
                cb_stub = tc.alloc(16, align=16)
                _stub_void(tc, cb_stub)
                # Read obj->transform[0] (+0x40) to place entities right next to tornado!
                ox = tc.read_f32(obj + 0x40) + 1.0
                oy = tc.read_f32(obj + 0x44)
                oz = tc.read_f32(obj + 0x48)
                ents = []
                for ex, ey, ez, is_prop in [
                    (ox - 0.01, oy + 0.5, oz, False),    # car distXZ < 0.0625, distSq <= 14.0625
                    (ox + 2.0, oy + 0.5, oz, False),     # car distXZ >= 0.0625, distSq <= 14.0625
                    (ox + 20.0, oy, oz + 20.0, False),   # car distSq >= 39.0625 (clears flags)
                    (ox + 1.0, oy, oz + 1.0, True),      # prop distSq < 39.0625
                ]:
                    e = tc.alloc(0x120, align=16)
                    tc.write_u8(e + 0xC8, 99)
                    tc.write_u8(e + 0xC6, 2 if is_prop else 1)
                    tc.write_u32(e + 0xF0, 0)
                    tc.write_u32(e + 0xD4, 0)
                    tc.write_s32(e + 0xFC, 0)
                    tc.write_u32(e + 0xAC, cb_stub)
                    if is_prop:
                        tc.write_bytes(e + 0x40, pack_vec4(ex, ey, ez, 1.0))
                        tc.write_u32(e + 0xA8, 0)
                    else:
                        sub = tc.alloc(0xA40, align=16)
                        core = tc.alloc(0x180, align=16)
                        tc.write_u32(e + 0xA8, sub)
                        tc.write_u32(sub + 0x0C, core)
                        tc.write_u32(sub + 0x1C, 0x40800000 if ex > ox + 10 else 0)
                        tc.write_bytes(core + 0xD0, pack_vec4(ex, ey, ez, 1.0))
                        tc.write_f32(core + 0x164, 1500.0)
                    ents.append(e)
                for i in range(len(ents) - 1):
                    tc.write_u32(ents[i] + 0xA0, ents[i + 1])
                _stub_ret_u32(tc, 0x0016BCC0, ents[0])
            else:
                _stub_ret_u32(tc, 0x0016BCC0, 0)
            self.assertOracleMatch("00170A70", tc, label=label, max_insns=1_000_000)

    # ---- 001573D0: camera/vehicle terrain raycast (inline ASM, 459 insns, previously 36.8%) ----
    def test_001573D0_all_raycast_pushout_and_recovery_paths(self):
        """Exercise cnt!=0, NULL tinfo/target, dist>4.6875, i=0/1/2, normal flip, timer, & 16-step recovery loop."""
        s0 = list_samples("001573D0")[0].name
        for label in [
            "cnt_nz_and_tinfo_null",
            "target_null_miss_fallback",
            "dist_gt46875_i0_recovery16_fallback",
            "dist_le46875_i1_pushout_flip",
            "i2_sub1_timer0_and_sub2_alt",
            "i2_timer_dec_to_pushout",
        ]:
            tc = TestCase.from_sample("001573D0", s0, ensure_vu0=True)
            ctx = tc.st["gpr"][4] & 0x0FFFFFFF
            act = tc.read_u32(ctx + 0x00) & 0x0FFFFFFF
            tpos = tc.st["gpr"][5] & 0x0FFFFFFF
            tidx = tc.read_s32(ctx + 0x40)
            _stub_void(tc, 0x00153E40)
            _stub_void(tc, 0x00156F90)
            if label == "cnt_nz_and_tinfo_null":
                # Stub 00163400 -> 1; stub 0014E240 -> sets res[0x20]=1, res[0x24]=0.5f, res[0x10..1C]=(1,0,0,0)
                _stub_ret(tc, 0x00163400, 1)
                tc.write_u32(0x0014E240, 0x24080001)  # addiu $t0, $zero, 1
                tc.write_u32(0x0014E244, 0xA4880020)  # sh $t0, 0x20($a0)
                tc.write_u32(0x0014E248, 0x3C083F00)  # lui $t0, 0x3F00 (0.5f)
                tc.write_u32(0x0014E24C, 0xAC880024)  # sw $t0, 0x24($a0)
                tc.write_u32(0x0014E250, 0x03E00008)  # jr $ra
                tc.write_u32(0x0014E254, 0x00000000)  # nop
                tc.write_u32(GP_BASE + 0x5B4 + tidx * 20, 0)  # tinfo = NULL
                tc.set_reg(6, 0)  # flag = 0
            elif label == "target_null_miss_fallback":
                _stub_ret(tc, 0x00163400, 0)
                # Stub 00162670 -> clears *a0 (field_5BC = 0) and returns 0.0f
                tc.write_u32(0x00162670, 0xAC800000)  # sw $zero, 0($a0)
                tc.write_u32(0x00162674, 0x03E00008)  # jr $ra
                tc.write_u32(0x00162678, 0x44800000)  # mtc1 $zero, $f0
                tc.set_reg(5, 0)  # target_pos = NULL
            elif label == "dist_gt46875_i0_recovery16_fallback":
                _stub_ret(tc, 0x00163400, 0)
                _stub_ret(tc, 0x00163120, 0)
                # Make target_pos far (> 4.6875) from act->pos and 00162670 always miss -> runs full 16-step loop + copy_qword!
                tc.write_bytes(act + 0x2F0, pack_vec4(0.0, 5.0, 0.0, 1.0))
                tc.write_bytes(tpos, pack_vec4(20.0, 5.0, 0.0, 1.0))
                tc.write_u32(0x00162670, 0xAC800000)
                tc.write_u32(0x00162674, 0x03E00008)
                tc.write_u32(0x00162678, 0x44800000)
            elif label == "dist_le46875_i1_pushout_flip":
                _stub_ret(tc, 0x00163400, 0)
                # Stub 00163120(a0, a1, &hit_tri [$a2], norm_v [$a3]): writes hit_tri=0, norm_v=(-1,0,0,0), returns 1
                tri_buf = tc.alloc(0x40, align=16)
                tc.write_bytes(tri_buf, pack_vec4(0.0, 5.0, 0.0, 1.0))
                tc.write_u32(GP_BASE + 0x820, tri_buf)  # D_001F1F10 = GP+0x820
                tc.write_bytes(act + 0x2F0, pack_vec4(1.0, 5.0, 0.0, 1.0))
                tc.write_bytes(tpos, pack_vec4(2.0, 5.0, 0.0, 1.0))
                # Write tiny stub at 00163120: *a2 = tri_idx_ptr (pointing to 0), a3[0] = -1.0f, return 1
                idx_slot = tc.alloc(4, align=16)
                tc.write_u32(idx_slot, 0)
                hi, lo = (idx_slot >> 16) & 0xFFFF, idx_slot & 0xFFFF
                tc.write_u32(0x00163120, 0x3C080000 | hi)   # lui $t0, hi
                tc.write_u32(0x00163124, 0x35080000 | lo)   # ori $t0, $t0, lo
                tc.write_u32(0x00163128, 0xACC80000)        # sw $t0, 0($a2)
                tc.write_u32(0x0016312C, 0x3C08BF80)        # lui $t0, 0xBF80 (-1.0f)
                tc.write_u32(0x00163130, 0xACE80000)        # sw $t0, 0($a3)
                tc.write_u32(0x00163134, 0xACE00004)        # sw $zero, 4($a3)
                tc.write_u32(0x00163138, 0xACE00008)        # sw $zero, 8($a3)
                tc.write_u32(0x0016313C, 0x03E00008)        # jr $ra
                tc.write_u32(0x00163140, 0x24020001)        # addiu $v0, $zero, 1
            elif label in ("i2_sub1_timer0_and_sub2_alt", "i2_timer_dec_to_pushout"):
                _stub_ret(tc, 0x00163400, 0)
                tri_buf = tc.alloc(0x40, align=16)
                tc.write_bytes(tri_buf, pack_vec4(0.0, 5.0, 0.0, 1.0))
                tc.write_u32(GP_BASE + 0x820, tri_buf)
                idx_slot = tc.alloc(4, align=16)
                hi, lo = (idx_slot >> 16) & 0xFFFF, idx_slot & 0xFFFF
                tc.write_u32(0x00163120, 0x3C080000 | hi)
                tc.write_u32(0x00163124, 0x35080000 | lo)
                tc.write_u32(0x00163128, 0xACC80000)
                tc.write_u32(0x0016312C, 0x3C083F80)        # +1.0f
                tc.write_u32(0x00163130, 0xACE80000)
                tc.write_u32(0x00163134, 0x03E00008)
                tc.write_u32(0x00163138, 0x24020002)        # return 2
                # Stub 00162670 -> sets *a0 = 1 and returns 0.5f (<= 0.625)
                tc.write_u32(0x00162670, 0x24080001)
                tc.write_u32(0x00162674, 0xAC880000)
                tc.write_u32(0x00162678, 0x3C083F00)
                tc.write_u32(0x0016267C, 0x03E00008)
                tc.write_u32(0x00162680, 0x44880000)
                tc.write_bytes(act + 0x2F0, pack_vec4(1.0, 5.0, 0.0, 1.0))
                tc.write_bytes(tpos, pack_vec4(2.0, 5.0, 0.0, 1.0))
                tinfo = tc.read_u32(GP_BASE + 0x5B4 + tidx * 20) & 0x0FFFFFFF
                sub1 = tc.read_u32(tinfo + 0x10) & 0x0FFFFFFF
                tc.write_f32(sub1 + 0x78, 0.2)
                tc.write_f32(ctx + 0x80, 0.0 if label == "i2_sub1_timer0_and_sub2_alt" else 0.01)
            self.assertOracleMatch("001573D0", tc, label=label)

    # ---- 00161DC0: static scene LOD + deferred slots (inline ASM, previously 28.6%) ----
    def test_00161DC0_all_lod_buckets_frustum_and_deferred_pass(self):
        """Construct active visible + deferred entries in 00161DC0/s000.json to cover ~95% of 00161DC0."""
        s0 = list_samples("00161DC0")[0].name
        for label, d0c0_ret, lod_shift in [
            ("res0_lod0_and_deferred", 0, -1000.0),
            ("res2_lod1_and_deferred", 2, 0.0),
            ("res3_lod2_and_deferred", 3, 50.0),
            ("res1_lod3_skip", 1, 500.0),
        ]:
            tc = TestCase.from_sample("00161DC0", s0, ensure_vu0=True)
            p1 = tc.st["gpr"][4] & 0x0FFFFFFF
            p2 = tc.st["gpr"][5] & 0x0FFFFFFF
            _stub_void(tc, 0x00160E40)
            _stub_void(tc, 0x00161890)
            _stub_ret(tc, 0x0012D0C0, d0c0_ret)
            # Allocate synthetic scene table with 6 entries covering:
            # 0..3: normal entries with entry+0x35 != 0xFF (same shift=0 on 0&1 to test visited_mask skip!), 0x5F & 0x20 on/off
            # 4..5: deferred entries (obj_sub+0x5F & 0x40 != 0) in slot 0 (i<2) and slot 3 (i>=2), 0x20 on/off
            eb0 = tc.alloc(0x40, align=16)
            eb0_c = tc.alloc(0x40, align=16)
            obj_arr = tc.alloc(0x40, align=16)
            ebc = tc.alloc(0x40, align=16)
            entries = tc.alloc(6 * 0x40, align=16)
            base_tbl = tc.alloc(0x100, align=16)
            idx_obj = tc.alloc(0x20, align=16)
            gs_ctx = tc.alloc(0x800, align=16)
            tc.write_u32(GP_BASE + 0x7C0, eb0)
            tc.write_u32(eb0 + 0x0C, eb0_c)
            tc.write_u32(eb0_c + 0x18, obj_arr)  # *(c_ptr + 6)
            tc.write_u32(GP_BASE + 0x7CC, ebc)
            tc.write_u32(ebc + 0x18, entries)
            tc.write_u32(ebc + 0x14, base_tbl)
            tc.write_u8(ebc + 0x11, 6)
            tc.write_u32(p2 + 0x5BC, idx_obj)
            tc.write_u8(idx_obj + 0x0A, 0)
            tc.write_u32(base_tbl + 0x3C, 0xFFFFFFFF)  # mask = all visible
            tc.write_bytes(p2 + 0x40, identity_mat4())
            tc.write_u32(GP_BASE - 0x7B50, gs_ctx)
            tc.write_f32(p1 + 0x1184, 10.0)
            tc.write_f32(p1 + 0x1188, 50.0)
            tc.write_f32(p1 + 0x118C, 200.0)

            entry_specs = [
                # (z, shift, lod_mask, f5f, b24, b25)
                (5.0 + lod_shift, 0, 0x0F, 0x00, 0, 0),
                (5.0 + lod_shift, 0, 0x0F, 0x20, 1, 0),    # same shift=0 -> hits visited_mask continue!
                (30.0 + lod_shift, 1, 0x0F, 0x20, 1, 0),
                (120.0 + lod_shift, 2, 0x00, 0x00, 0, 0),  # lod_mask==0 -> hits bit-miss continue!
                (10.0, 3, 0xFF, 0x40, 0, 0),               # deferred slot 0 (i < 2)
                (20.0, 4, 0xFF, 0x60, 1, 3),               # deferred slot 3 (i >= 2, bit 0x20 set)
            ]
            for i, (zv, sh, lmask, f5f, b24, b25) in enumerate(entry_specs):
                e = entries + i * 0x40
                tc.write_bytes(e + 0x20, pack_vec4(0.0, 0.0, zv, 1.0))
                tc.write_f32(e + 0x30, 0.0)
                tc.write_u8(e + 0x34, sh)
                tc.write_u8(e + 0x35, lmask)
                tc.write_f32(e + 0x38, 1.0)
                o = tc.alloc(0x20, align=16)
                osub = tc.alloc(0x80, align=16)
                tc.write_u32(o + 0x10, osub)
                tc.write_u8(osub + 0x5F, f5f)
                tc.write_u8(osub + 0x24, b24)
                tc.write_u8(osub + 0x25, b25)
                tc.write_u32(obj_arr + i * 4, o)
            self.assertOracleMatch("00161DC0", tc, label=label)

    # ---- 00132970 & 00133980: active item rendering paths (naked ASM, previously 48.6% & 45.0%) ----
    def test_00132970_and_00133980_active_items_and_subflags(self):
        """Exercise active item loops (hasBit==0, subFlags 0x80/0x1000/0x200/0x100/0, sound table) in 00132970 & 00133980."""
        # 00132970
        s_2970 = list_samples("00132970")[0].name
        for label, sub_flags, unk_0 in [
            ("item_flag80_not200_snd", 0x0080, 0),
            ("item_flag1000_200_nosnd", 0x1200, -1),
            ("item_flag0_nosnd", 0x0000, -1),
        ]:
            tc = TestCase.from_sample("00132970", s_2970, ensure_vu0=True)
            ctx = tc.st["gpr"][4] & 0x0FFFFFFF
            _stub_void(tc, 0x0012C340)
            _stub_void(tc, 0x001C0530)
            # Allocate live gs_ctx + DMA buf and patch audioHandler vtable pointers at D_001F7B50+0xD920/0xD930
            gs_ctx = tc.alloc(0x800, align=16)
            dma_buf = tc.alloc(0x4000, align=16)
            tc.write_u32(gs_ctx + 0x570, dma_buf)
            tc.write_u32(gs_ctx + 0x574, dma_buf)
            tc.write_u32(GP_BASE - 0x7B50, gs_ctx)
            # SoundTableEntry for unk_0 == 0 via func_00164530(0)
            if unk_0 >= 0:
                se = tc.alloc(0x40, align=16)
                ste = tc.alloc(0x40, align=16)
                tc.write_u32(se + 0x10, ste)
                _stub_ret_u32(tc, 0x00164530, se)
            # Audio handler vtable targets
            ah = tc.read_u32(GP_BASE - 0x3DA0) & 0x0FFFFFFF  # D_001ED950 / D_001F7B50
            # Stub the vtable function pointers in D_001ED920 / D_001ED930 (4 entries each)
            vt_stub = tc.alloc(16, align=16)
            _stub_void(tc, vt_stub)
            for vt_addr in (0x001ED920, 0x001ED930):
                for k in range(4):
                    tc.write_u32(vt_addr + k * 4, vt_stub)
            tc.write_u32(ctx + 0x0C, 0x00020000)
            tc.write_s32(ctx + 0x170, 0)
            tc.write_s32(ctx + 0x174, 1)
            tc.write_s32(ctx + 0x178, 1)
            tc.write_u32(ctx + 0x160, 0)
            tc.write_bytes(ctx + 0x120, identity_mat4())
            items = tc.read_u32(ctx + 0x184) & 0x0FFFFFFF
            tc.write_s32(items + 0x30, -1)
            tc.write_u32(items + 0x34, 0x00008002)  # hits 0x2A check + 0x8000 emitter!
            tc.write_u32(items + 0x54, 0)
            tc.write_f32(items + 0x50, 2.0)
            tc.write_s32(ctx + 0x10, unk_0)
            tc.write_u32(ctx + 0x14, sub_flags)
            tc.write_f32(ctx + 0x20, 1.0)
            tc.write_f32(ctx + 0x24, 0.0)
            self.assertOracleMatch("00132970", tc, label=label, max_insns=1_000_000)

        # 00133980: active items (clear skip bit 0x04000000 on item[0], exercise subFlags 0x80, 0x1000, 0x100, 0x200)
        s_3980 = list_samples("00133980")[0].name
        for label, sub_flags, unk_0 in [
            ("item_flag80_200", 0x0280, -1),
            ("item_flag1000_snd", 0x1000, 0),
            ("item_flag100_nosnd", 0x0100, -1),
            ("item_flag0_nosnd", 0x0000, -1),
        ]:
            tc = TestCase.from_sample("00133980", s_3980, ensure_vu0=True)
            ctx = tc.st["gpr"][4] & 0x0FFFFFFF
            _stub_void(tc, 0x001561E0)
            _stub_void(tc, 0x00156210)
            _stub_void(tc, 0x001562A0)
            _stub_void(tc, 0x00156830)
            _stub_void(tc, 0x00154B90)
            tc.write_u32(ctx + 0x0C, 0x00020000)
            tc.write_s32(ctx + 0x170, 0)
            tc.write_s32(ctx + 0x178, 1)
            tc.write_u32(ctx + 0x160, 0)
            tc.write_bytes(ctx + 0x120, identity_mat4())
            items = tc.read_u32(ctx + 0x184) & 0x0FFFFFFF
            tc.write_s32(items + 0x30, -1)
            tc.write_u32(items + 0x34, 0)
            tc.write_f32(items + 0x50, 1.5)
            tc.write_s32(ctx + 0x10, unk_0)
            tc.write_u32(ctx + 0x14, sub_flags)
            tc.write_f32(ctx + 0x20, 1.0)
            tc.write_f32(ctx + 0x24, 0.0)
            self.assertOracleMatch("00133980", tc, label=label, max_insns=1_000_000)

    # ---- 0016C3A0: RR_HandleCact full aRSL resource-table resolution path ----
    def test_0016C3A0_full_arsl_resource_resolution(self):
        """Exercise the else/aRSL branch of 0016C3A0 with 2 table entries (non-zero & zero key2)."""
        tc = TestCase.synthetic(load_vu0=False)
        # Buffer containing 2 tagged records: tACT (0x74414354) + aRSL (0x6152534C)
        tact = bytearray(0x30)
        struct.pack_into("<3I", tact, 0, 0x74414354, 0x30, 0x15)
        tact[0x0C] = ord("Z")  # unhandled tag -> enters else branch
        # aRSL record: +0 id, +4 size (0x0C + 2*8 = 0x1C), +8 type (0x15), +0xC..: pairs (k1, k2)
        # Note: func_00127DB0 returns record start (not +0xC), so arsl+4 is size, arsl+8 is table[0],
        # table[1], table[2] = entry 0 (k1, k2), table[3], table[4] = entry 1 (k1, k2).
        arsl = bytearray(0x20)
        struct.pack_into("<3I", arsl, 0, 0x6152534C, 0x1C, 0x15)
        struct.pack_into("<4I", arsl, 0x0C, 0x1111, 0x2222, 0x3333, 0x0000)
        buf = tc.alloc_bytes(bytes(tact) + bytes(arsl), align=16, guard=16)
        arg0 = tc.alloc(0x40, align=16, guard=16)
        tc.write_u32(arg0 + 0, buf)
        tc.write_u32(arg0 + 32, 0x15)
        tc.write_u32(arg0 + 36, len(tact) + len(arsl))
        tc.write_u8(GP_BASE + 0xACF, 0)  # D_001F21BF = 0 -> enters aRSL path!
        _stub_ret_u32(tc, 0x00127C90, 0x01C54320)
        _stub_ret_u32(tc, 0x0016D300, 0x00190000)
        _stub_ret_u32(tc, 0x0016C1F0, 0x01C60000)
        _stub_void(tc, 0x00121230)
        tc.set_args(arg0)
        self.assertOracleMatch("0016C3A0", tc, label="arsl_resolve_2entries", ret_kind="void", must_reach=(0x00127C90, 0x0016C1F0, 0x00121230))

    # ---- 0013F580: car visual effects, nitro trails, sparks, & 4-wheel surface FX (naked ASM, 1579 insns) ----
    def test_0013F580_car_effects_nitro_sparks_and_wheels(self):
        """Force nitro/boost/pro-boost/sparks/high-speed/4-wheel surface branches in 0013F580."""
        s0 = list_samples("0013F580")[0].name
        cases = [
            # (label, param3, a0c, spd154, vz78, f9f4, c74, t918, b4, w6b0, has_a34)
            ("fx_off_param3_0", 0, 0.5, 5.0, 5.0, 0x10000000, 0, 0.0, 0.5, 0x0F, True),
            ("fx_mid_a0c_boost_20", 1, 0.6, 5.0, 5.0, 0x10000024, 0, 0.2, 0.9, 0x0F, True),
            ("fx_hi_a0c_proboost_8020", 1, 2.5, 5.0, 15.0, 0x10008024, 1, 0.2, 0.5, 0x0F, True),
            ("fx_slow_boost_sparks", 1, 1.2, 1.5, 1.0, 0x10004024, 0, 0.2, 0.9, 0x0F, False),
            ("fx_no_boost_highspeed", 1, 2.5, 6.0, 15.0, 0x10000004, 1, 0.0, 0.5, 0x0F, False),
            ("fx_airborne_w6b0_0", 1, 2.5, 6.0, 15.0, 0x10008020, 0, 0.0, 0.5, 0x00, False),
        ]
        for lbl, p3, a0c, spd154, vz78, f9f4, c74, t918, b4, w6b0, has_a34 in cases:
            tc = TestCase.from_sample("0013F580", s0, ensure_vu0=True)
            car = tc.st["gpr"][4] & 0x0FFFFFFF
            sub_c = tc.read_u32(car + 0x0C) & 0x0FFFFFFF
            _stub_void(tc, 0x001CD740)
            _stub_void(tc, 0x00125200)
            _stub_void(tc, 0x00130510)
            _stub_void(tc, 0x00131150)
            _stub_ret(tc, 0x00125B50, 1)
            tc.set_reg(5, p3)
            tc.write_f32(car + 0xA0C, a0c)
            tc.write_f32(sub_c + 0x154, spd154)
            tc.write_f32(sub_c + 0x78, vz78)
            tc.write_f32(sub_c + 0xB4, b4)
            tc.write_u32(car + 0x9F4, f9f4)
            tc.write_s32(car + 0x74, c74)
            tc.write_f32(car + 0x918, t918)
            tc.write_u8(car + 0x6B0, w6b0)
            if has_a34:
                tc.write_u32(car + 0xA34, tc.alloc(0x40, align=16))
            self.assertOracleMatch("0013F580", tc, label=lbl, max_insns=1_000_000)

    # ---- 00191A80: car-select screen (naked ASM, 2956 insns) ----
    def test_00191A80_car_select_init_1p_2p_and_states(self):
        """Exercise 00191A80 init (base+6=1), 1P & 2P modes, sub-states 460/461/78e/7c8/7c2."""
        s0 = list_samples("00191A80")[0].name
        cases = [
            # (label, b6, prev_st, num_p, b460, b461, b7c8, b78e, s7c2)
            ("init_from_4b0_1p", 1, 0x4B0, 1, 0, 0, 0, 0, 0),
            ("init_from_4b0_2p_neg", 1, 0x4B0, 2, 0, 0, -1, 0, 0),
            ("init_from_other_1p", 1, 0x100, 1, 0, 0, 0, 0, 0),
            ("state_460_0_461_0", 0, 0x100, 1, 0, 0, 0, 0, 0),
            ("state_460_1_461_1_78e_1", 0, 0x100, 1, 1, 1, 1, 1, -10),
            ("state_460_1_461_2_2p_78e_2", 0, 0x100, 2, 1, 2, 1, 2, 10),
            ("state_460_2_461_1_7c8_100", 0, 0x100, 1, 2, 1, 100, 3, 0),
        ]
        for lbl, b6, prev_st, num_p, b460, b461, b7c8, b78e, s7c2 in cases:
            tc = TestCase.from_sample("00191A80", s0, ensure_vu0=True)
            base = tc.read_u32(GP_BASE + 0x120C) & 0x0FFFFFFF
            # Stub external UI/model loaders that might touch uncaptured pages during synthetic state transitions
            _stub_void(tc, 0x001A64B0)
            _stub_void(tc, 0x001A55F0)
            tc.write_u8(base + 6, b6)
            tc.write_bytes(base + 2, struct.pack("<h", prev_st))
            tc.write_u8(0x0022871A, num_p)
            tc.write_u8(base + 0x460, b460)
            tc.write_u8(base + 0x461, b461)
            tc.write_s8(base + 0x7C8, b7c8)
            tc.write_u8(base + 0x78E, b78e)
            tc.write_bytes(base + 0x7C2, struct.pack("<h", s7c2))
            self.assertOracleMatch("00191A80", tc, label=lbl, ret_kind="void", max_insns=2_000_000)


if __name__ == "__main__":
    unittest.main()
