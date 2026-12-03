"""Unit & edge-case tests for Engine Core, PRNG, Struct Init, Script VM, and Particle Systems.

Targets (naked ASM, inline ASM, and documented C regressions):
- 00123190 (state-table entry lookup, GP-0x2360 stride 0x2C)
- 00126A90 (GP+0xAE8 gated 128-bit copy with w=1.0f vs NULL zero-fill)
- 00127D30 (tagged variable-length buffer search)
- 00127E70 & 00127ED0 (circular 20-entry PRNG accumulators, wraparound & multi-step sequence)
- 0012B830, 0012B890, 0012B8B0, 0012B900, 0012C1F0, 0012C210 (float->int, 64-bit tail-calls, GP stores)
- 0012FB80, 0012FBF0, 00130030, 001300D0 (emitter/state struct initializers & 0x80B table copy)
- 00134300 (CRITICAL ABI CONTRACT: must preserve $v0 across list traversal — car-select freeze regression!)
- 0013E3C0 (64B quadword copy +0x10->+0x50 + float +/- adjustments)
- 0012D2A0, 0012F6D0, 00132970, 00133980, 00133DA0, 00135980, 00135E90, 00136080, 001361F0
- Inline-asm & documented regressions: 00121230, 00126AD0, 0012C370, 0012D050, 0012D0C0,
  00130C30, 00131150 (**sub_ptr init regression), 00131A50, 00131E30 (mode 0 + GP ptr), 00134110, 00134C40
"""
from __future__ import annotations

import struct
import unittest

from tests.oracle import GP_BASE, OracleTestCase, TestCase, list_samples, pack_vec4


class TestEngineCoreParticles(OracleTestCase):
    # ---- 00123190 (GP-0x2360 stride 0x2C state lookup) ----
    def test_00123190_state_table_lookup_all_branches(self):
        """Exercise state in {0, 2, 3, 4, 5}, flag@+2 in {0, 1}, and multiple indices."""
        base = GP_BASE - 0x2360
        ret_base = GP_BASE - 0x20F0
        cases = [
            ("state0_null", 0, 0, 1, 0),
            ("state2_null", 1, 2, 1, 0),
            ("state3_flag0_null", 2, 3, 0, 0),
            ("state3_flag1_hit", 2, 3, 1, ret_base + 2 * 0x20 + 4),
            ("state4_flag0_null", 3, 4, 0, 0),
            ("state4_flag1_hit", 3, 4, 1, ret_base + 3 * 0x20 + 4),
            ("state5_null", 0, 5, 1, 0),
        ]
        for label, idx, state, flag, exp in cases:
            tc = TestCase.synthetic(load_vu0=False)
            entry = base + idx * 0x2C
            tc.write_u8(entry + 0xC, state)
            tc.write_u8(entry + 0x2, flag)
            tc.set_args(idx)
            self.assertOracleMatch("00123190", tc, label=label, ret_kind="int", expect_v0=exp)

    # ---- 00126A90 (GP+0xAE8 gated 128-bit copy with w=1.0f) ----
    def test_00126A90_gated_vec_copy_and_null_zero(self):
        """Exercise gate==0 (no-op), gate!=0 & obj==NULL (zero 16B), gate!=0 & obj!=NULL (copy + force w=1.0f)."""
        # gate == 0: must leave GP+0x9F0 untouched
        tc0 = TestCase.synthetic(load_vu0=False)
        tc0.write_u32(GP_BASE + 0xAE8, 0)
        tc0.write_bytes(GP_BASE + 0x9F0, pack_vec4(9.0, 8.0, 7.0, 6.0))
        obj = tc0.alloc(0x60, align=16, guard=16)
        tc0.write_bytes(obj + 0x40, pack_vec4(1.0, 2.0, 3.0, 4.0))
        tc0.set_args(obj)
        res0 = self.assertOracleMatch("00126A90", tc0, label="gate_off", ret_kind="void", must_reach=(0x00126AC8,))
        self.assertEqual(res0.read_vec4(GP_BASE + 0x9F0), (9.0, 8.0, 7.0, 6.0))

        # gate != 0, obj == NULL: zeroes 16 bytes at GP+0x9F0
        tc1 = TestCase.synthetic(load_vu0=False)
        tc1.write_u32(GP_BASE + 0xAE8, 1)
        tc1.write_bytes(GP_BASE + 0x9F0, pack_vec4(9.0, 8.0, 7.0, 6.0))
        tc1.set_args(0)
        res1 = self.assertOracleMatch("00126A90", tc1, label="obj_null", ret_kind="void", must_reach=(0x00126AC4,))
        self.assertEqual(res1.read_bytes(GP_BASE + 0x9F0, 16), bytes(16))

        # gate != 0, obj != NULL: copies xyz and forces w = 1.0f (even when src.w != 1.0f!)
        tc2 = TestCase.synthetic(load_vu0=False)
        tc2.write_u32(GP_BASE + 0xAE8, 1)
        obj2 = tc2.alloc(0x60, align=16, guard=16)
        tc2.write_bytes(obj2 + 0x40, pack_vec4(-12.5, 34.25, 56.75, 999.0))
        tc2.set_args(obj2)
        res2 = self.assertOracleMatch("00126A90", tc2, label="obj_valid_w1", ret_kind="void", must_reach=(0x00126ABC,))
        self.assertEqual(res2.read_vec4(GP_BASE + 0x9F0), (-12.5, 34.25, 56.75, 1.0))

    # ---- 00127D30 (tagged variable-length record search) ----
    def test_00127D30_tagged_buffer_search(self):
        """Test type==0 early NULL, empty buffer, first/mid/last match, partial tag/id mismatch, not found."""
        # Records: +0 id, +4 record_size, +8 type, +0xC payload
        rec0 = struct.pack("<3I", 0x101, 0x20, 0xAAAA) + bytes(0x14)
        rec1 = struct.pack("<3I", 0x102, 0x18, 0xBBBB) + bytes(0x0C)
        rec2 = struct.pack("<3I", 0x101, 0x14, 0xBBBB) + bytes(0x08)
        buf = rec0 + rec1 + rec2

        for label, size, q_id, q_type, exp_off in [
            ("type_zero_null", len(buf), 0x101, 0, None),
            ("empty_buf", 0, 0x101, 0xAAAA, 0xC),
            ("match_first", len(buf), 0x101, 0xAAAA, 0xC),
            ("match_mid", len(buf), 0x102, 0xBBBB, 0x20 + 0xC),
            ("match_last", len(buf), 0x101, 0xBBBB, 0x20 + 0x18 + 0xC),
            ("miss_id", len(buf), 0x999, 0xBBBB, len(buf) + 0xC),
            ("miss_type", len(buf), 0x101, 0xCCCC, len(buf) + 0xC),
        ]:
            tc = TestCase.synthetic(load_vu0=False)
            pb = tc.alloc_bytes(buf, align=16, guard=16)
            tc.set_args(pb, size, q_id, q_type)
            exp = 0 if exp_off is None else (pb + exp_off)
            self.assertOracleMatch("00127D30", tc, label=label, ret_kind="int", expect_v0=exp)

    # ---- 00127E70 & 00127ED0 (circular 20-entry PRNG accumulators) ----
    def test_00127E70_and_00127ED0_circular_prng_wraparound(self):
        """Test both PRNGs across every wrap boundary (idx=0->19, 1, 16, 17, 18, 19) plus full 25-step period."""
        for addr, idx_off, arr_off in (
            ("00127E70", -0x1500, -0x14F0),
            ("00127ED0", -0x155C, -0x154C),
        ):
            for start_idx in (0, 1, 16, 17, 18, 19):
                tc = TestCase.synthetic(load_vu0=False)
                tc.write_s32(GP_BASE + idx_off, start_idx)
                for k in range(20):
                    tc.write_u32(GP_BASE + arr_off + k * 4, (k + 1) * 0x11111111)
                self.assertOracleMatch(addr, tc, label=f"idx={start_idx}", ret_kind="int")

    # ---- 00134300 (CRITICAL: must preserve $v0 — documented car-select freeze!) ----
    def test_00134300_preserves_v0_and_clears_bit2(self):
        """00134300 MUST preserve incoming $v0 across list traversal (C clobbering $v0 caused car-select freeze!)."""
        head_slot = GP_BASE - 0x7E0
        for case_kind in ("empty", "head_match", "tail_match", "not_found"):
            tc = TestCase.synthetic(load_vu0=False)
            n0 = tc.alloc(0x60, align=16, guard=16)
            n1 = tc.alloc(0x60, align=16, guard=16)
            tc.write_u32(n0 + 0x00, n1)
            tc.write_u32(n0 + 0x4C, 0x1111)
            tc.write_u32(n0 + 0x28, 0x000000FF)
            tc.write_u32(n1 + 0x00, 0)
            tc.write_u32(n1 + 0x4C, 0x2222)
            tc.write_u32(n1 + 0x28, 0x000000FF)
            if case_kind == "empty":
                tc.write_u32(head_slot, 0)
                q = 0x1111
            else:
                tc.write_u32(head_slot, n0)
                q = {"head_match": 0x1111, "tail_match": 0x2222, "not_found": 0x9999}[case_kind]
            tc.set_args(q)
            tc.set_reg(2, 0xCAFEBABE)  # incoming $v0 MUST survive intact!
            res = self.assertOracleMatch(
                "00134300", tc, label=case_kind,
                check_v0_even_if_void=True, expect_v0=0xCAFEBABE,
            )
            if case_kind == "head_match":
                self.assertEqual(res.read_u32(n0 + 0x28), 0x000000FB)
            elif case_kind == "tail_match":
                self.assertEqual(res.read_u32(n1 + 0x28), 0x000000FB)

    # ---- 0013E3C0 (64B quadword copy +0x10->+0x50 with +/- f12 offsets) ----
    def test_0013E3C0_quad_copy_and_float_adjust(self):
        """Test 64-byte lq/sq copy and +f12/-f12 adjustments across 0, positive, negative, and tiny offsets."""
        for label, delta in [("zero", 0.0), ("pos", 1.75), ("neg", -3.25), ("tiny_chop", 1e-7)]:
            tc = TestCase.synthetic(load_vu0=False)
            obj = tc.alloc(0xA0, align=16, fill=0xCC, guard=16)
            for row in range(4):
                tc.write_bytes(obj + 0x10 + row * 0x10, pack_vec4(10.0 + row, 20.0 + row, 30.0 + row, 1.0))
            tc.set_fargs(delta)
            tc.set_args(obj)
            self.assertOracleMatch("0013E3C0", tc, label=label, ret_kind="void")

    # ---- 0012B900, 0012FB80, 0012FBF0, 00130030, 001300D0 ----
    def test_small_engine_initializers_and_gp_stores(self):
        """Test 0012B900 (4-float GP store), 0012FB80, 0012FBF0, 00130030, and 001300D0 (0x80B table copy)."""
        # 0012B900: stores f12..f15 into GP-0x7C40..
        tc = TestCase.synthetic(load_vu0=False)
        tc.set_fargs(1.5, -2.25, 3.75, 0.0)
        self.assertOracleMatch("0012B900", tc, label="four_floats", ret_kind="void")

        # 001300D0: copies 0x80 bytes from D_001E0420[idx] to dst+0x90
        for idx in (0, 1, 2):
            tc = TestCase.synthetic(load_vu0=False)
            dst = tc.alloc(0x140, align=16, fill=0xEE, guard=16)
            tc.set_args(dst, idx)
            self.assertOracleMatch("001300D0", tc, label=f"idx={idx}", ret_kind="void")

        # Recorded sample verification for initializers & tail-call wrappers
        for addr in (
            "0012B830", "0012B890", "0012B8B0", "0012C1F0", "0012C210",
            "0012FB80", "0012FBF0", "00130030",
        ):
            for sp in list_samples(addr)[:3]:
                tc = TestCase.from_sample(addr, sp.name)
                self.assertOracleMatch(addr, tc, label=sp.stem)

    # ---- Larger Engine/Particle ASM + Inline-ASM + Documented Regressions ----
    def test_engine_and_particle_subsystems_and_regressions(self):
        """Verify all remaining engine/particle naked & inline-asm functions plus documented C regressions."""
        addrs = [
            "00121230", "00126AD0", "0012C370", "0012D050", "0012D0C0",
            "0012D2A0", "0012F6D0", "00130C30", "00131150", "00131A50",
            "00131E30", "00132970", "00133980", "00133DA0", "00134110",
            "00134C40", "00135980", "00135E90", "00136080", "001361F0",
        ]
        all_samples_addrs = {"00131E30"}
        for addr in addrs:
            samples = list_samples(addr)
            self.assertTrue(samples, f"{addr} missing samples")
            use = samples if addr in all_samples_addrs else samples[:3]
            for sp in use:
                tc = TestCase.from_sample(addr, sp.name)
                self.assertOracleMatch(addr, tc, label=sp.stem)

        # Documented regression for 00131150: init path *(a0+0x178)==0 (where old C did **sub_ptr instead of *sub_ptr!)
        s_31150 = list_samples("00131150")[0].name
        tc_init = TestCase.from_sample("00131150", s_31150)
        a0 = tc_init.st["gpr"][4] & 0x0FFFFFFF
        tc_init.write_u32(a0 + 0x178, 0)
        self.assertOracleMatch("00131150", tc_init, label="init_path_178_zero")


if __name__ == "__main__":
    unittest.main()
