"""Oracle tests for the D-cache helpers now in C with inline cache instructions: 00109BB8 (index writeback-
invalidate of [start, end]), 00109CF0 (index invalidate, no samples: run from 00109BB8's states) and 0010BCB0
(hit writeback of [addr, addr + size): size <= 0, remainder-only, 8-line blocks, unaligned ends). $v0 / $v1 are
randomised and compared for 0010BCB0 so that its untouched-$v0 contract (callers read it back) is checked too.
"""
from __future__ import annotations

import random
import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples


class TestDcacheOps(OracleTestCase):
    def _run(self, fn, src, args, rng, n, kind):
        samples = [sp.name for sp in list_samples(src)]
        for k in range(n):
            with self.subTest(fn=fn, k=k):
                tc = TestCase.from_sample(src, samples[k % len(samples)])
                tc.set_args(*args(rng))
                tc.set_reg64(2, rng.getrandbits(64))
                tc.set_reg64(3, rng.getrandbits(64))
                self.assertOracleMatch(fn, tc, label=f"{fn}:{k}", ret_kind=kind)

    def test_index_ops(self):
        rng = random.Random(0xDC)

        def rng_range(r):
            lo = r.choice((0, 0x100000, r.getrandbits(32), 0x00200000 + r.randrange(0, 0x100000)))
            return lo, r.choice((lo, lo + r.randrange(0, 0x4000), 0xFFFFFFFF, max(0, lo - 64)))

        for fn in ("00109BB8", "00109CF0"):
            self._run(fn, "00109BB8", rng_range, rng, 12, "void")  # void (callers declare void)

    def test_writeback_range(self):
        rng = random.Random(0xBC)

        def rng_buf(r):
            addr = r.choice((0x00300000, 0x00300000 + r.randrange(64), r.randrange(0x01000000)))
            size = r.choice((0, -5, 1, 63, 64, 65, 7 * 64, 8 * 64, 8 * 64 + 1, 17 * 64 + 3, r.randrange(1, 0x4000)))
            return addr, size

        self._run("0010BCB0", "0010BCB0", rng_buf, rng, 40, "int")


if __name__ == "__main__":
    unittest.main()
