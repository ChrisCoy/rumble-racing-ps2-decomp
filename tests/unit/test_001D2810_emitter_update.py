"""Oracle tests for 001D2810 (per-frame effect / sound object update: 001D2800, emitter position from the gp-15068
table row obj[3142], 001D61C0, 001D27F0, the empty hooks, 001D2600, 001D25D0).

The cases vary the table row obj[3142] (0..3), the value $a1 passed to 001D2800 and the incoming $a0 upper half.
allow_reloc_ptrs: 001D2600 copies a partly uninitialised stack record into the heap, and one of the stale words
is the return address 001D61C0 saved (0x001D2860 in the original, a C-segment address in any relocated copy, the
old naked one included); that word is data nobody reads.
"""
from __future__ import annotations

import random
import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples

FN = "001D2810"


class TestEmitterUpdate001D2810(OracleTestCase):
    def test_variants(self):
        rng = random.Random(0x1D2810)
        samples = [sp.name for sp in list_samples(FN)]
        for i in range(30):
            with self.subTest(i=i):
                tc = TestCase.from_sample(FN, samples[i % len(samples)])
                a0 = tc.st["gpr"][4]
                obj = (a0 if isinstance(a0, int) else int(a0, 16)) & 0xFFFFFFFF
                tc.write_u8(obj + 3142, rng.randrange(4))
                tc.set_reg64(5, rng.choice((0, 1, 2, rng.getrandbits(8))))
                self.assertOracleMatch(FN, tc, label=str(i), ret_kind="void", allow_reloc_ptrs=True)


if __name__ == "__main__":
    unittest.main()
