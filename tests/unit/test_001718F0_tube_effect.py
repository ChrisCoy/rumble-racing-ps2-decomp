"""Oracle tests for 001718F0 (boost "tube" effect: cubic path + 7-vertex rings sent as 14-vertex strips).

The recorded samples share one configuration: alpha byte obj+0xF4 != 128, render-state dirty bytes already 1,
and the strip pass always due (gp-0x65E0 != frame). These cases start from the samples and vary the alpha byte
(128 selects the other blend), the dirty bytes (+0x40/+0x90/+0x130), whether the strip pass runs, the path
endpoints / raise heights / ring growth, the pending packet size R+0x608, and a NULL camera block
(*(gp+0x3B0) == 0 -> identity view matrix).

Not reachable from here: the identity fallbacks for cam+0x80 / cam+0x100 (pointer + offset is never NULL), the
second packet flush (R+0x600 is cleared by the first 0012DF70 and nothing in between sets it) and the negative
strip-size rounding (the strip renderer only advances its write pointer).
"""
from __future__ import annotations

import random
import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples

GP = 0x001F16F0
FN = "001718F0"


def _a0(tc: TestCase) -> int:
    g = tc.st["gpr"][4]
    return (g if isinstance(g, int) else int(g, 16)) & 0xFFFFFFFF


class TestTubeEffect001718F0(OracleTestCase):
    def _case(self, rng: random.Random, sample: str) -> TestCase:
        tc = TestCase.from_sample(FN, sample, ensure_vu0=True)
        obj = _a0(tc)
        rs = tc.read_u32(GP - 0x7B50)
        tc.write_u8(obj + 0xF4, rng.choice((128, 128, 64, 255, 0)))
        for off in (0x40, 0x90, 0x130):
            tc.write_u8(rs + off, rng.choice((0, 1, 1, 3)))
        if rng.random() < 0.25:
            tc.write_u32(GP - 0x65E0, tc.read_u32(GP - 0x236C))   # strip pass already done this frame
        for base in (0x40, 0x80):
            for k in range(3):
                v = tc.read_f32(obj + base + 4 * k)
                tc.write_f32(obj + base + 4 * k, v + rng.uniform(-3.0, 3.0))
        for off in (0xD0, 0xE4, 0xE8):
            tc.write_f32(obj + off, rng.uniform(-2.0, 4.0))
        lo = rng.uniform(0.0, 2.0)
        tc.write_f32(obj + 0xEC, lo)
        tc.write_f32(obj + 0xF0, lo + rng.uniform(0.0, 9.0))
        tc.write_f32(GP + 0xFF4, rng.uniform(0.0, 1.0))
        if rng.random() < 0.3:
            tc.write_u32(rs + 0x608, rng.randrange(1, 8))
        if rng.random() < 0.15:
            tc.write_u32(GP + 0x3B0, 0)
        return tc

    def test_variants(self):
        rng = random.Random(0x1718F0)
        samples = [sp.name for sp in list_samples(FN)]
        for i in range(36):
            sample = samples[i % len(samples)]
            with self.subTest(i=i, sample=sample):
                tc = self._case(rng, sample)
                self.assertOracleMatch(FN, tc, label=f"{i}:{sample}", ret_kind="void")


if __name__ == "__main__":
    unittest.main()
