"""Oracle tests for 00154E30 (camera: concatenate the 5 view sub-matrices with matrix a1, or reset to identity).

The original loads a1 into vf1-vf4 once and runs VU0 microprograms 0x0 / 0x80:
row c of each product = sum_j B[j] * a1[c][j], with B = s0+0x140.. (vf5-8 / vf13-16).
The recorded samples never reached this path with a non-trivial a1, so a C version with the operands swapped
passed replay/vary and only failed in the 00134C40 call tree. These cases use random matrices, a NULL a0
(s0 = *(gp+0x3B0)), an a1 that aliases an output block (00132970 passes s5+0x120 = s0+0x120), and the NULL-a1
identity path.
"""
from __future__ import annotations

import random
import struct
import unittest

from tests.oracle import OracleTestCase, TestCase

GP = 0x001F16F0  # the game's _gp; the function reads *(gp + 0x3B0) when a0 == NULL


def _rand_block(rng: random.Random, n_floats: int) -> bytes:
    return struct.pack(f"<{n_floats}f", *(rng.uniform(-4.0, 4.0) for _ in range(n_floats)))


class TestCameraMatrixConcat00154E30(OracleTestCase):
    def _case(self, rng: random.Random, *, a0_null: bool, a1_mode: str) -> TestCase:
        tc = TestCase.synthetic(load_vu0=True)
        s0 = tc.alloc(0x400, align=16, guard=16)
        tc.write_bytes(s0, _rand_block(rng, 0x400 // 4))
        if a1_mode == "separate":
            a1 = tc.alloc(64, align=16, guard=16)
            tc.write_bytes(a1, _rand_block(rng, 16))
        elif a1_mode == "alias":
            a1 = s0 + 0x120
        else:
            a1 = 0
        if a0_null:
            tc.set_reg(28, GP)
            tc.write_u32(GP + 0x3B0, s0)
            tc.set_args(0, a1)
        else:
            tc.set_args(s0, a1)
        return tc

    def test_concat_and_identity(self):
        rng = random.Random(0x154E30)
        for i in range(24):
            for a0_null in (False, True):
                for mode in ("separate", "alias", "null"):
                    with self.subTest(i=i, a0_null=a0_null, mode=mode):
                        tc = self._case(rng, a0_null=a0_null, a1_mode=mode)
                        self.assertOracleMatch("00154E30", tc, label=f"{i}:{a0_null}:{mode}", ret_kind="void")


if __name__ == "__main__":
    unittest.main()
