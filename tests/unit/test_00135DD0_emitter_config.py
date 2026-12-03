"""Oracle tests for 00135DD0 (emitter configuration record built in place on its own stack frame, then 00134230).

The record is at sp+0x10 of a 288-byte frame and 001300F0 (called from 00134230) copies bytes of it that 00135DD0 never
writes, so the stale stack below the caller matters: the cases vary both the argument and the bytes of that frame.
"""
from __future__ import annotations

import random
import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples

FN = "00135DD0"


def _reg32(tc: TestCase, n: int) -> int:
    g = tc.st["gpr"][n]
    return (g if isinstance(g, int) else int(g, 16)) & 0xFFFFFFFF


class TestEmitterConfig00135DD0(OracleTestCase):
    def test_recorded_samples(self):
        for sp in list_samples(FN):
            with self.subTest(sample=sp.name):
                self.assertOracleMatch(FN, TestCase.from_sample(FN, sp.name), label=sp.stem)

    def test_argument_and_stale_frame(self):
        rng = random.Random(0x135DD0)
        samples = [sp.name for sp in list_samples(FN)]
        args = [None, 0, 1, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF]
        for i in range(24):
            sample = samples[i % len(samples)]
            arg = args[i % len(args)]
            with self.subTest(i=i, sample=sample, arg=arg):
                tc = TestCase.from_sample(FN, sample)
                if arg is not None:
                    tc.set_reg(4, arg)
                sp = _reg32(tc, 29)
                for off in range(0x10, 0x120, 4):   # the 288-byte frame the original is about to use
                    if rng.random() < 0.8:
                        tc.write_u32(sp - 0x120 + off, rng.getrandbits(32))
                self.assertOracleMatch(FN, tc, label=f"{i}:{sample}")


if __name__ == "__main__":
    unittest.main()
