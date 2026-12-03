"""More inputs for functions that only had one oracle execution.

Two sources, both compared with the original bit for bit and both listed in data/single_case_vectors.json:
  * "recorded": changes (memory words read, argument registers) applied to a recorded sample;
  * "synthetic": seeds for make_case() below (four arguments, each a small integer, a random word or a guarded random buffer).
Only inputs that the original can execute offline and that match are listed; inputs that differ are reported, not stored.
"""
from __future__ import annotations

import json
import pathlib
import random
import unittest

from tests.oracle import GP_BASE, OracleTestCase, TestCase

DATA = pathlib.Path(__file__).resolve().parent / "data" / "single_case_vectors.json"
SMALL = (0, 1, 2, 3, 4, 7, 16, 255, 0xFFFF, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF)


def make_case(addr: str, seed: int) -> TestCase:
    rng = random.Random(f"{addr}:{seed}")
    tc = TestCase.synthetic()
    args = []
    for _ in range(4):
        kind = rng.random()
        if kind < 0.45:
            args.append(tc.alloc_bytes(bytes(rng.randrange(256) for _ in range(0x180)), align=16, guard=16))
        elif kind < 0.8:
            args.append(rng.choice(SMALL))
        else:
            args.append(rng.getrandbits(32))
    tc.set_args(*args)
    for _ in range(rng.randrange(0, 4)):      # a few globals reached through $gp
        tc.write_u32(GP_BASE + 4 * rng.randrange(-0x1F00, 0x1F00), rng.choice(SMALL))
    return tc


class TestSingleCaseVariations(OracleTestCase):
    def test_recorded_variations(self):
        for addr, vecs in json.loads(DATA.read_text())["recorded"].items():
            for i, v in enumerate(vecs):
                with self.subTest(fn=addr, vec=i):
                    self.assertMutatedFastMatch(addr, v["sample"], v["muts"], label=f"{addr}_{i}", max_insns=1_000_000)

    def test_synthetic_variations(self):
        for addr, seeds in json.loads(DATA.read_text())["synthetic"].items():
            for seed in seeds:
                with self.subTest(fn=addr, seed=seed):
                    self.assertOracleMatch(addr, make_case(addr, seed), label=f"{addr}/{seed}", max_insns=200_000)


if __name__ == "__main__":
    unittest.main()
