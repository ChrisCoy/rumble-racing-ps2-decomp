"""Oracle sweep for 00121780 (Euler angles -> 3x3 rotation via VU0 microprogram 0x2C0).

Angles at 0, +-pi and +-pi/2 give zero sines/cosines. The microprogram computes each lane as MULA + MADD/MSUB
including zero lanes, so it yields +0.0 where a plain FPU product gives -0.0. The difference showed up as 3-byte
RAM divergences in the savestate lockstep. The cases are built from a recorded sample so the runtime sine table
(gp+2388) is real.
"""
from __future__ import annotations

import itertools
import math
import unittest

from tests.oracle import OracleTestCase, TestCase

ANGLES = (0.0, -0.0, math.pi, -math.pi, math.pi / 2, -math.pi / 2, 0.3, -2.0 * math.pi)


class TestRotation00121780SignOfZero(OracleTestCase):
    def test_zero_sign_sweep(self):
        for rx, ry, rz in itertools.product(ANGLES, repeat=3):
            with self.subTest(rx=rx, ry=ry, rz=rz):
                tc = TestCase.from_sample("00121780", ensure_vu0=True)
                out = tc.alloc(64)
                tc.set_args(out)
                tc.set_fargs(rx, ry, rz)
                self.assertOracleMatch("00121780", tc, label=f"{rx:.3f},{ry:.3f},{rz:.3f}", ret_kind="void")


if __name__ == "__main__":
    unittest.main()
