"""Oracle tests for 00183C10 (frontend menu tick: fade, screen transition, attract-demo timer, popups, prompts).

The recorded samples visit most screens (base[0] = 100..2000) but almost always in the steady state: no fade
running, no pending transition, the attract timer low. Each case keeps the sample's own screen (so its handler
runs on memory that was captured for it) and varies the dispatcher state around it:
  fade: gp+0x1304 (0 / 1 in / -1 out) and gp+0x1300 level, pending screen base[2], previous screen base[1],
  base+6/+7/+8/+9/+0xC/+0x22 flags, base[5] / base[0x68] / base[0x10] ramps, the attract timer base+0x18
  (>= 0x8CA1 starts the demo cycle via D_00228721), the popup selectors D_0022871E / D_00228720,
  the player count D_0022871A and base+0x461, and the pad status bytes D_001EF39C[0] / [0x2C] (00123160; < 2
  shows the "press start" prompts).
A quarter of the cases force a screen no sample recorded (600, 1400..1974, 2000); its handler then runs on another
screen's memory (or an unknown screen id, which runs no handler). D_00228721 also takes values >= 4, which make the demo-cycle wrap land on the reset branch.
Cases whose screen handler cannot run on the varied state in the original are skipped (counted).
"""
from __future__ import annotations

import random
import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples

GP = 0x001F16F0
FN = "00183C10"
D_0022871E = 0x0022871E
D_00228720 = 0x00228720
D_00228721 = 0x00228721
D_0022871A = 0x0022871A
D_001EF39C = 0x001EF39C


class TestFrontendDispatch00183C10(OracleTestCase):
    def _case(self, rng: random.Random, sample: str) -> TestCase:
        tc = TestCase.from_sample(FN, sample)
        b = tc.read_u32(GP + 0x120C)
        cur = tc.read_u32(b) & 0xFFFF
        if rng.random() < 0.25:
            cur = rng.choice((600, 1400, 1500, 1600, 1700, 1800, 1900, 1974, 2000, 50))
            tc.write_u16(b, cur)
        tc.write_u16(GP + 0x1304, rng.choice((0, 0, 1, 0xFFFF)))
        tc.write_u32(GP + 0x1300, rng.choice((0, 0x80, 0xF8, 0x100, 0x100, 0x180)))
        tc.write_u16(b + 4, rng.choice((0xFFFF, 0xFFFF, 0, 800, 100, 600, cur)))
        tc.write_u16(b + 2, rng.choice((0xFFFF, 100, 200, 400, cur)))
        for off in (6, 7, 8, 9, 0xC):
            tc.write_u8(b + off, rng.choice((0, 0, 1)))
        tc.write_u8(b + 0x22, rng.choice((0, 0, 1, 2)))
        tc.write_u16(b + 0x20, rng.choice((1, 60, 119, 120)))
        tc.write_u16(b + 10, rng.choice((0, 3, 200)))
        tc.write_u16(b + 0xD0, rng.choice((0x400, 0x3F0, 0xF000, 0x100)))
        tc.write_u32(b + 0x18, rng.choice((0, 20, 0x8CA0, 0x8CA1, 0x9000)))
        tc.write_u8(D_00228721, rng.choice((0, 1, 2, 3, 7, 200)))
        tc.write_u16(D_0022871E, rng.choice((0, 0, 1, 100)))
        tc.write_u8(D_00228720, rng.choice((0, 1)))
        tc.write_u8(D_0022871A, rng.choice((0, 1, 2)))
        tc.write_u8(b + 0x461, rng.choice((0, 2)))
        tc.write_u8(D_001EF39C, rng.choice((0, 1, 2, 2)))
        tc.write_u8(D_001EF39C + 0x2C, rng.choice((0, 1, 2, 2)))
        return tc

    def test_variants(self):
        rng = random.Random(0x183C10)
        samples = [sp.name for sp in list_samples(FN)]
        ran = skipped = 0
        for i in range(260):
            sample = samples[i % len(samples)]
            with self.subTest(i=i, sample=sample):
                tc = self._case(rng, sample)
                try:
                    self.assertOracleMatch(FN, tc, label=f"{i}:{sample}", ret_kind="void", max_insns=3_000_000)
                    ran += 1
                except AssertionError as e:
                    if "original ELF failed to execute" not in str(e):
                        raise
                    skipped += 1
        self.assertGreater(ran, 170, f"only {ran} cases ran ({skipped} skipped)")


if __name__ == "__main__":
    unittest.main()
