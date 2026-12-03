"""Oracle tests for the 52 EE kernel syscall stubs (li $v1,N; syscall; jr $ra), now C with an inline `syscall`.

19 of them have no recorded samples, so every stub is run from a recorded machine state of 00109620 (FlushCache)
with random argument registers $a0..$t3 (including 128-bit upper halves and the incoming $v0 / $v1), and compared
on the logged syscall event (number + the argument registers the kernel reads), $v0 / $v1 and memory.
"""
from __future__ import annotations

import random
import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples

STUBS = (
    "00108FA0 00108FC0 001090A0 001090B0 001090D0 001090E0 001090F0 00109100 00109110 00109120 00109130 "
    "00109140 00109150 00109160 00109170 00109180 00109190 001091A0 001091C0 001091E0 00109230 00109250 "
    "00109290 001092A0 001092C0 001092D0 001092E0 00109310 00109320 00109380 001093A0 001093B0 001093C0 "
    "001093D0 001093E0 001093F0 00109620 00109650 00109670 001096C0 001096E0 00109710 00109730 00109740 "
    "00109750 00109760 00109770 00109780 00109790 001097A0 001097B0 001097D0"
).split()
SRC = "00109620"


class TestSyscallStubs(OracleTestCase):
    def test_all_stubs(self):
        rng = random.Random(0x5C)
        samples = [sp.name for sp in list_samples(SRC)]
        for fn in STUBS:
            for k in range(6):
                with self.subTest(fn=fn, k=k):
                    tc = TestCase.from_sample(SRC, samples[k % len(samples)])
                    for r in range(4, 12):
                        tc.set_reg128(r, rng.getrandbits(64) if k else rng.getrandbits(32), rng.getrandbits(64) if k > 3 else 0)
                    tc.set_reg64(2, rng.getrandbits(64))
                    tc.set_reg64(3, rng.getrandbits(64))
                    self.assertOracleMatch(fn, tc, label=f"{fn}:{k}", ret_kind="int")


if __name__ == "__main__":
    unittest.main()
