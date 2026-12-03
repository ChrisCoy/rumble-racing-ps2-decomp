"""Oracle tests for 00145050 (race car constructor).

The recorded samples create AI cars (driver +198 == 7) with mid-range wheelbases and the dust flag table set, so
the human / no-dust emitter variants, the wheelbase clamps and the long-wheelbase steering formula never ran.
These cases start from the samples and vary:
  driver +198 (1 = human), D_00228722 and the class flag byte gp+0xA87 (dust emitters for AI cars), gp+0xACF
  (emitter budget), the class tag byte gp+0xA82 (9 / 27 / 33 set flag 0x10000), the wheelbase *(p+52)+48
  (< 3.75 and > 15.77 clamp, >= 13.57 selects the other steering formula), the extra-parts table p+32 (NULL, the
  sample's table with its count cut down, or its first part switched to type 2 -> 00144B30).
Not reachable: the shadow-off branch (flag 0x40000000 is never set by the time it is tested).
"""
from __future__ import annotations

import random
import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples

GP = 0x001F16F0
FN = "00145050"
D_00228722 = 0x00228722


def _a0(tc: TestCase) -> int:
    g = tc.st["gpr"][4]
    return (g if isinstance(g, int) else int(g, 16)) & 0xFFFFFFFF


class TestCarCreate00145050(OracleTestCase):
    def _case(self, rng: random.Random, sample: str) -> TestCase:
        tc = TestCase.from_sample(FN, sample)
        p = _a0(tc)
        drv = tc.read_u32(p + 44)
        cls = tc.read_u8(drv + 311)
        tc.write_u8(drv + 198, rng.choice((1, 7, 7)))
        tc.write_u8(D_00228722, rng.choice((0, 1)))
        tc.write_u8(GP + 0xA87 + 8 * cls, rng.choice((0, 1, 4, 5)))
        tc.write_u8(GP + 0xACF, rng.choice((0, 1)))
        tc.write_u8(GP + 0xA82 + 8 * cls, rng.choice((0, 3, 9, 27, 33)))
        tc.write_f32(tc.read_u32(p + 52) + 48, rng.choice((1.0, 3.7, 6.0, 13.0, 13.6, 15.0, 15.8, 22.0)))
        r = rng.random()
        if r < 0.25:
            tc.write_u32(p + 32, 0)
        elif r < 0.5 and tc.read_u32(p + 32):
            parts = tc.read_u32(p + 32)
            tc.write_u32(parts + 4, rng.randrange(0, tc.read_u32(parts + 4) + 1))
        elif r < 0.7 and tc.read_u32(p + 32):
            tc.write_s32(tc.read_u32(p + 32) + 8, rng.choice((2, 3)))
        return tc

    def test_variants(self):
        rng = random.Random(0x145050)
        samples = [sp.name for sp in list_samples(FN)]
        for i in range(48):
            sample = samples[i % len(samples)]
            with self.subTest(i=i, sample=sample):
                tc = self._case(rng, sample)
                self.assertOracleMatch(FN, tc, label=f"{i}:{sample}", ret_kind="int")


if __name__ == "__main__":
    unittest.main()
