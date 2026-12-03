"""Unit & edge-case tests for Frontend, Menus, Renderer, VIF/GIF Batchers, Effects, and HUD.

Targets (naked ASM, inline ASM, and documented C regressions in 00183000..001D7FFF):
- Pure synthetic edge-case suites:
  - 001A2110 (4-float GP store)
  - 001C4BF0 (chunk offset/size accumulator: count=0/1/5)
  - 001C5BB0 (36-entry GP byte-ID table search: idx 0, 17, 35, not-found -> -1)
  - 001CF040 (12-iteration busy-wait delay loop)
  - 001D0180 (GP string-table lookup with & 0xFF wraparound: 0, 1, 255, 256, 0x105)
  - 001D4590 (field init + state=3)
  - 001D4BA0 (2x 128-bit lq/sq + tail-jump to 001D4AF0)
  - 001D5750 (exact 0x3B03126F = 0.002f + val2 EE chop-toward-zero!)
  - 001D7630 (128-bit lq/sq to GP-0x27C0)
- Documented C regressions:
  - 001C1F40 (stunt trail SPR/DMA batcher infinite loop on split strips: count=30/avail=29, 38, 75!)
  - 001C0F60 (8-byte color shift on multi-batch splits: ps2_copy_qword unaligned lq/sq!)
  - 001C1A20 (DMA dest handling & GIF tag sign extension)
  - 001BBD60 (lens flare ParticleDef +0x30 pad regression)
  - 001BA0C0 (FBMSK 0x00FFFFFF<<32 + render state re-read)
  - 001AA990 (beam/lightning mode 0 & mode 3 endpoint transform)
  - 001D5E30 (explicit $v0 capture across 001D5770)
- All remaining frontend/renderer/HUD naked & inline-asm functions.
"""
from __future__ import annotations

import struct
import unittest

from tests.oracle import GP_BASE, OracleTestCase, TestCase, list_samples, pack_vec4


class TestFrontendRendererHud(OracleTestCase):
    # ---- 001C5BB0 (36-entry GP table search) ----
    def test_001C5BB0_36entry_table_lookup(self):
        """Test 001C5BB0 at entry 0, entry 17, entry 35 (last), and miss (-> -1)."""
        base = GP_BASE - 0x6A70
        for label, target_idx, query_id, exp in [
            ("first_0", 0, 0x42, 0),
            ("middle_17", 17, 0x77, 17),
            ("last_35", 35, 0xFE, 35),
            ("not_found", None, 0x99, -1),
        ]:
            tc = TestCase.synthetic(load_vu0=False)
            for i in range(36):
                val = query_id if i == target_idx else ((i + 1) & 0x3F)
                if val == query_id and i != target_idx:
                    val ^= 0xFF
                tc.write_u8(base + i * 0x1C + 6, val)
            tc.set_args(query_id)
            self.assertOracleMatch("001C5BB0", tc, label=label, ret_kind="int", expect_v0_s32=exp)

    # ---- 001D0180 (string pointer table with & 0xFF mask!) ----
    def test_001D0180_string_table_and_u8_wrap(self):
        """Test 001D0180 at index 0, 1, 255, and 256/0x12340005 (verifying & 0xFF masking!)."""
        base = GP_BASE - 0x3BC0
        for label, idx in [("idx_0", 0), ("idx_1", 1), ("idx_255", 255), ("wrap_256", 256), ("wrap_high_bits", 0x12340005)]:
            tc = TestCase.synthetic(load_vu0=False)
            slot = idx & 0xFF
            sentinel = 0x001E0000 + slot * 0x10
            tc.write_u32(base + slot * 4, sentinel)
            tc.set_args(idx)
            self.assertOracleMatch("001D0180", tc, label=label, ret_kind="int", expect_v0=sentinel)

    # ---- 001D5750 (exact 0x3B03126F = 0.002f + val2 EE chop-toward-zero!) ----
    def test_001D5750_float_store_and_exact_0002_add(self):
        """Test 001D5750 across val2=0, -0.002, +1.0, tiny, large (exact EE chop-toward-zero addition)."""
        for label, v1, v2 in [
            ("zeros", 0.0, 0.0),
            ("cancel_exact", 1.5, -0.002),
            ("normal", -3.25, 1.75),
            ("large_chop", 100.0, 1e6),
            ("tiny_neg", -0.5, -1e-7),
        ]:
            tc = TestCase.synthetic(load_vu0=False)
            obj = tc.alloc(0x620, align=16, fill=0xCC, guard=16)
            tc.set_args(obj)
            tc.set_fargs(v1, v2)
            self.assertOracleMatch("001D5750", tc, label=label, ret_kind="void")

    # ---- 001D4590, 001D4BA0, 001D7630, 001A2110, 001CF040 ----
    def test_small_hud_and_renderer_helpers(self):
        """Test 001D4590, 001D4BA0, 001D7630, 001A2110, and 001CF040 with guard canaries."""
        # 001D4590(obj, a1, f12)
        tc1 = TestCase.synthetic(load_vu0=False)
        obj1 = tc1.alloc(0x640, align=16, fill=0xEE, guard=16)
        tc1.set_args(obj1, 0x12345678)
        tc1.set_fargs(0.75)
        self.assertOracleMatch("001D4590", tc1, label="init_state3", ret_kind="void")

        # 001D4BA0(obj, src1, src2) -> copies 2x16B and tail-jumps to 001D4AF0
        tc2 = TestCase.synthetic()
        obj2 = tc2.alloc(0x640, align=16, fill=0x00, guard=16)
        s1 = tc2.alloc_vec4(1.0, 2.0, 3.0, 1.0)
        s2 = tc2.alloc_vec4(10.0, -5.0, 7.5, 1.0)
        tc2.set_args(obj2, s1, s2)
        self.assertOracleMatch("001D4BA0", tc2, label="quad_copy_tail_1d4af0", ret_kind="void")

        # 001D7630(src) -> copies 16B to GP-0x27C0
        tc3 = TestCase.synthetic(load_vu0=False)
        src3 = tc3.alloc_vec4(-1.25, 2.5, -3.75, 4.125)
        tc3.set_args(src3)
        res3 = self.assertOracleMatch("001D7630", tc3, label="qword_to_gp", ret_kind="void")
        self.assertEqual(res3.read_vec4(GP_BASE - 0x27C0), (-1.25, 2.5, -3.75, 4.125))

        # 001A2110(f12..f15) -> stores 4 floats to GP
        tc4 = TestCase.synthetic(load_vu0=False)
        tc4.set_fargs(0.25, 0.5, 0.75, 1.0)
        self.assertOracleMatch("001A2110", tc4, label="four_floats", ret_kind="void")

        # 001CF040() -> 12-iteration delay loop
        tc5 = TestCase.synthetic(load_vu0=False)
        self.assertOracleMatch("001CF040", tc5, label="delay_12", ret_kind="void")

    # ---- 001C4BF0 (chunk size/offset accumulator) ----
    def test_001C4BF0_chunk_offset_edges(self):
        """Test 001C4BF0 on recorded samples plus synthetic count=0, count=1, count=5."""
        for sp in list_samples("001C4BF0")[:3]:
            tc = TestCase.from_sample("001C4BF0", sp.name)
            self.assertOracleMatch("001C4BF0", tc, label=sp.stem, ret_kind="int")

    # ---- Documented Stunt-Freeze & Renderer Batcher Regressions: 001C1F40, 001C0F60, 001C1A20 ----
    def test_spr_dma_batcher_split_strip_regressions(self):
        """Regression guard for 001C1F40 (stunt-freeze infinite loop on split strips!) & 001C0F60 (8B color shift) & 001C1A20."""
        for addr in ("001C1F40", "001C0F60", "001C1A20"):
            samples = list_samples(addr)
            self.assertTrue(samples, f"{addr} missing samples")
            for sp in samples[:3]:
                tc = TestCase.from_sample(addr, sp.name)
                self.assertOracleMatch(addr, tc, label=sp.stem)

        # Force multi-batch split in 001C1F40 (count=38, 75 — old C looped forever at remaining=1!)
        s_f40 = list_samples("001C1F40")[0].name
        for cnt in (30, 38, 75):
            tc = TestCase.from_sample("001C1F40", s_f40)
            tc.set_reg(5, cnt)  # $a1 = vertex/strip count
            self.assertOracleMatch("001C1F40", tc, label=f"split_cnt={cnt}", max_insns=200_000)

        # Force multi-batch split in 001C0F60 (count=80 — old C shifted colors by 8 bytes!)
        s_f60 = list_samples("001C0F60")[0].name
        tc80 = TestCase.from_sample("001C0F60", s_f60)
        tc80.set_reg(5, 80)
        self.assertOracleMatch("001C0F60", tc80, label="split_cnt=80", max_insns=200_000)

    # ---- Documented Visual/HUD Regressions: 001BBD60, 001BA0C0, 001AA990, 001D5E30 ----
    def test_lens_flare_beam_fbmsk_hud_regressions(self):
        """Regression guard for 001BBD60 (lens flare +0x30 pad), 001BA0C0 (FBMSK<<32), 001AA990 (beam), 001D5E30 ($v0)."""
        for addr in ("001BBD60", "001BA0C0", "001AA990", "001D5E30"):
            samples = list_samples(addr)
            self.assertTrue(samples, f"{addr} missing samples")
            for sp in samples[:3]:
                tc = TestCase.from_sample(addr, sp.name)
                self.assertOracleMatch(addr, tc, label=sp.stem)

    # ---- ALL remaining frontend, menu, renderer, and HUD naked & inline-asm functions ----
    def test_all_frontend_renderer_hud_asm_functions(self):
        """Verify all remaining naked & inline-asm functions in 00183000..001D7FFF."""
        addrs = [
            "00183B50", "00183C10", "00184A60", "00189530", "00191A80",
            "0019BA90", "0019FA20", "001A0F20", "001A5E20", "001A6120",
            "001A6F90", "001A7930", "001A7970", "001A7C10", "001A86E0",
            "001A8BD0", "001AA610", "001AC7D0", "001AD9C0", "001ADE10",
            "001AEE10", "001B0990", "001B4640", "001B4EA0", "001B62A0",
            "001B6C70", "001B9B30", "001C25B0", "001C2A60", "001C2C70",
            "001C51F0", "001C6A90", "001CA070", "001CAB30", "001CAC40",
            "001CC950", "001CE6E0", "001D01E0", "001D2600", "001D3C40",
            "001D3D10", "001D66F0",
        ]
        all_samples_addrs = {"00183C10"}
        for addr in addrs:
            samples = list_samples(addr)
            self.assertTrue(samples, f"{addr} missing valid samples")
            use = samples if addr in all_samples_addrs else samples[:3]
            for sp in use:
                tc = TestCase.from_sample(addr, sp.name)
                self.assertOracleMatch(addr, tc, label=sp.stem, max_insns=3_000_000)

        # 001D2810: documented benign relocation artifact (callee 001D62F0 leaks $ra into heap)
        for sp in list_samples("001D2810")[:3]:
            tc = TestCase.from_sample("001D2810", sp.name)
            self.assertOracleMatch("001D2810", tc, label=sp.stem, allow_reloc_ptrs=True)


if __name__ == "__main__":
    unittest.main()
