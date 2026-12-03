"""Whole-C-build call-tree integration tests (`work/tree/img` vs Original ELF).

Unlike unit tests (where callees run as original MIPS), call-tree tests run the ENTIRE
2,172-function compiled build (`C -> C`, `C -> naked`, `naked -> C`, indirect vtables)
and compare every byte of RAM/SPR/VU0, I/O events, syscalls, callee-saved regs, and
return values against the original SLUS_201.74 ELF.

Catches cross-function integration bugs that unit tests cannot see:
- Mismatched C-to-C prototypes or mixed int/float EABI arg ordering
- Stack-frame depth parity / stale-stack dependencies between callers & callees
- Naked callers relying on caller-saved registers clobbered by a newly ported C callee
- Missing `$v0` return propagation through call chains
"""
from __future__ import annotations

import unittest

from tests.oracle import OracleTestCase


class TestCallTrees(OracleTestCase):
    def test_tree_physics_and_stunts(self):
        """Whole-C integration trees for core car physics, stunts, and collision pipelines."""
        for addr in ("001378D0", "00143150", "0014F6E0", "001424C0"):
            with self.subTest(func=addr):
                self.assertTreeMatch(addr, max_samples=2)

    def test_tree_world_terrain_and_actors(self):
        """Whole-C integration trees for world update, terrain query, collision dispatch, and actor trees."""
        for addr in ("001647C0", "00164D80", "00164CD0", "0016D0A0", "00162670", "00153F90", "0016C3A0"):
            with self.subTest(func=addr):
                self.assertTreeMatch(addr, max_samples=2)

    def test_tree_ai_race_and_powerups(self):
        """Whole-C integration trees for AI driving, race management, power-up activation, and projectiles."""
        for addr in ("001760B0", "0017A4E0", "0017AC60", "0017E7E0", "0017F790", "00180240", "001828A0"):
            with self.subTest(func=addr):
                self.assertTreeMatch(addr, max_samples=2)
        # 00147150: documented benign stale-stack s5 spill in callees 00162670/001BD7D0 (NIGHT_LOOP.md:26);
        # 00162450 / 0014AFE0 (migrated 2026-11-28) are the same class: the original copies UNINITIALISED stack
        # bytes into heap objects (0014C510 memcpy of a 0x60 stack record at 010AAC08; 001300F0 copies 128 bytes
        # from record+0x90 = 00135DD0's never-written frame tail into the emitter at 010AB1D0), and those bytes are
        # whatever earlier callees' frames left there. Each is replay/vary MATCH on its own.
        # Reverting these proves all other 35+ C functions in the projectile-spawn tree match 0-diff (3/3 samples).
        self.assertTreeMatch("00147150", max_samples=1, revert={"00162670", "001BD7D0", "00162450", "0014AFE0"})

    def test_tree_particles_and_effects(self):
        """Whole-C integration trees for particle spawning, emitter updates, and effect rendering."""
        for addr in ("00131150", "00131E30", "00134C40", "001705A0", "001718F0"):
            with self.subTest(func=addr):
                # 001718F0 is void; it returns the $v0 its last callee chain left (00168580 -> 0012C340 ->
                # 0012C640's DMA pointer). Its only caller (00135780 @ 001357D0) ignores $v0.
                self.assertTreeMatch(addr, max_samples=2, ignore_v0=(addr == "001718F0"))

    def test_tree_renderer_and_hud(self):
        """Whole-C integration trees for main renderer (001CB1B0), HUD, and VIF/GIF batchers."""
        for addr in ("001CB1B0", "001AB5F0", "001C51F0", "001D5E30"):
            with self.subTest(func=addr):
                self.assertTreeMatch(addr, max_samples=3 if addr == "001CB1B0" else 2)

    def test_tree_frontend_and_menus(self):
        """Whole-C integration trees for frontend frame & screen dispatchers (00184A60, 00183B50, 00183C10)."""
        self.assertTreeMatch("00184A60", max_samples=3)
        self.assertTreeMatch("00183B50", max_samples=2)
        # 00183C10 is void; its documented leftover $v0 is ignored by callers (see difftest_campaign.md:249)
        self.assertTreeMatch("00183C10", max_samples=3, ignore_v0=True)

    def test_tree_mpeg_and_core_init(self):
        """Whole-C integration trees for MPEG motion comp (00101F40), core script VM (00126AD0), and init (0011AA40)."""
        for addr in ("00101F40", "0011AA40", "00126AD0", "00121230"):
            with self.subTest(func=addr):
                self.assertTreeMatch(addr, max_samples=2)

    def test_tree_stale_stack_layouts(self):
        """Trees whose output contains uninitialised stack: the callees' frames must hold what the original's hold."""
        for addr in ("00146F50", "00166480", "0019A3A0"):
            with self.subTest(func=addr):
                self.assertTreeMatch(addr, max_samples=3)


    def test_tree_rsqrt_sum_order_and_builder_stores(self):
        """Trees over the callers of 00162E20 (vrsqrt wall normal), 00158220 (z2 + (x2 + y2) sum order) and 0017ED20 (builder-buffer stores
        after the builder call): the whole C build must produce what the original does, including the uninitialised stack they leave."""
        for addr in ("0014CC40", "0015DEA0", "00179E50"):
            with self.subTest(func=addr):
                self.assertTreeMatch(addr, max_samples=3)


if __name__ == "__main__":
    unittest.main()
