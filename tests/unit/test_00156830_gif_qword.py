"""Oracle tests for 00156830 (queue a 128-bit $a0 qword / empty tag plus the per-mode trailer into the packet at
D_00000490). The callers pass the value in the full 128-bit $a0, so the cases vary both halves independently
(zero, low only, high only, both), the mode $a1 (0..3, other values, upper bits set) and the packet index gp+948.
"""
from __future__ import annotations

import random
import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples

GP = 0x001F16F0
FN = "00156830"


class TestGifQword00156830(OracleTestCase):
    def test_variants(self):
        rng = random.Random(0x156830)
        samples = [sp.name for sp in list_samples(FN)]
        for i in range(60):
            with self.subTest(i=i):
                tc = TestCase.from_sample(FN, samples[i % len(samples)])
                shape = i % 4
                lo = 0 if shape in (0, 2) else rng.getrandbits(64)
                hi = 0 if shape in (0, 1) else rng.getrandbits(64)
                tc.set_reg128(4, lo, hi)
                tc.set_reg64(5, rng.choice((0, 1, 2, 3, 4, 0xFF, 0x102, rng.getrandbits(64))))
                tc.write_s32(GP + 948, 16 * rng.randrange(0, 8))
                self.assertOracleMatch(FN, tc, label=str(i), ret_kind="void")


if __name__ == "__main__":
    unittest.main()
