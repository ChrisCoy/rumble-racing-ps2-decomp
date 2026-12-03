"""Oracle tests for the 00143150 block at 0014436C-00144420: the byte car+0xA2E selects one of two unit axes, and the
component of the velocity (*(car+0xC)+0x60) along that axis is removed.

  (byte & 0x0C) == 0x0C -> axis at +0xC0; otherwise (byte & 0xC0) == 0xC0 -> axis at +0xA0; otherwise untouched.

The byte is written by the vtable callee *(*(car+0x14)+4) that 00143150 calls just before the block, so the recorded
samples never reach it. The callee is replaced (in the shared RAM image, for both sides) by a stub that stores the byte
and a known velocity; the block itself and everything after it run unmodified. The C used to lack this block.
"""
from __future__ import annotations

import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples

FN = "00143150"
AXIS_C0 = 0x144384   # first instruction of the +0xC0 branch
AXIS_A0 = 0x1443E0   # first instruction of the +0xA0 branch
VELOCITY = (0x40500000, 0xBFC00000, 0x40F80000, 0x3F000000)


def _car(tc: TestCase) -> int:
    g = tc.st["gpr"][4]
    return (g if isinstance(g, int) else int(g, 16)) & 0xFFFFFFFF


def _case(sample: str, flags: int) -> TestCase:
    tc = TestCase.from_sample(FN, sample, ensure_vu0=True)
    target = tc.read_u32(tc.read_u32(_car(tc) + 0x14) + 4)
    code = [0x24080000 | flags, 0xA0880A2E, 0x8C89000C]   # li t0,flags ; sb t0,0xA2E(a0) ; lw t1,0xC(a0)
    for k, v in enumerate(VELOCITY):
        code += [0x3C080000 | (v >> 16), 0xAD280060 + 4 * k]   # lui t0 ; sw t0,0x60+4k(t1)
    # non-zero w lanes of both source axes (car+0xA6C / car+0xA8C): the subtraction covers w too
    code += [0x3C084020, 0xAC880A6C, 0x3C08BF60, 0xAC880A8C, 0x03E00008, 0]
    for k, w in enumerate(code):
        tc.write_u32(target + 4 * k, w)
    return tc


class TestLandingAxes00143150(OracleTestCase):
    def test_every_flag_combination(self):
        for sp in list_samples(FN):
            for flags, reach in ((0x00, ()), (0x04, ()), (0x08, ()), (0x40, ()), (0x80, ()), (0x48, ()), (0x84, ()),
                                 (0x0C, (AXIS_C0,)), (0x0F, (AXIS_C0,)), (0x1C, (AXIS_C0,)), (0xCC, (AXIS_C0,)),
                                 (0xC0, (AXIS_A0,)), (0xC4, (AXIS_A0,)), (0xC8, (AXIS_A0,)), (0xFF, (AXIS_C0,))):
                with self.subTest(sample=sp.name, flags=f"{flags:02X}"):
                    self.assertOracleMatch(FN, _case(sp.name, flags), label=f"{sp.stem}:{flags:02X}", must_reach=reach)


if __name__ == "__main__":
    unittest.main()
