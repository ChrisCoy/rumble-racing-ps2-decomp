"""Synthetic oracle tests for 0013A090 (per-wheel force limits).

The recorded samples only reach 136/397 instructions and miss the main driving branch (steering angle / recovery
timer, 0013A2A0-0013A444). This sweep covers ~392/397 instructions.

It also pins down the register contract: the original never writes $v0, and its only caller (0013C818) re-reads
$v0 after the jal. Each case seeds a distinctive $v0 and requires it back unchanged. A C build that used $v0 as
scratch broke the live physics A/B tests (car speeds +20%).
"""
from __future__ import annotations

import random
import unittest

from tests.oracle import OracleTestCase, TestCase

V0_SENTINEL = 0x5A5A00C1


def make_case(rng: random.Random) -> TestCase:
    r = rng.choice
    tc = TestCase.synthetic(load_vu0=False)
    v = tc.alloc(0xA00)
    sub = tc.alloc(0x200)
    outs = [tc.alloc(16) for _ in range(4)]
    idx = r((0, 1, 3))
    tc.write_u32(v + 0x1C, r((0, 0, 0, 0x02000000)))
    tc.write_f32(v + 0x198, r((-1.0, 0.0, 1.0)))
    tc.write_f32(v + 0x6A8, r((0.5, -0.5, 1.5)))
    tc.write_bytes(v + 0x150, bytes([r((0, 1, 2, 0xFF))]))
    tc.write_f32(v + 0x190, r((0.0, 1.0)))
    tc.write_u32(v + 0x2B0 + idx * 4, r((0, 1, 2, 3)))
    tc.write_u32(v + 0x0C, sub)
    tc.write_f32(sub + 0x78, r((0.3, -1.0, 2.0, 1.4)))
    tc.write_f32(v + 0x698 + idx * 4, r((-0.5, 0.0, 0.01, 0.5, 1.0, 2.0)))
    tc.write_f32(v + 0x9F0, r((0.5, 0.0, 1.0, -1.0)))
    tc.write_f32(v + 0x918, r((0.0, 1.0)))
    tc.write_u32(v + 0x9F4, r((0, 0x10000)))
    tc.write_f32(sub + 0xA4, r((0.1, 0.8, -0.9)))
    tc.write_f32(sub + 0xC4, r((0.1, 0.8, -0.75, 0.0, 0.5)))
    tc.write_f32(sub + 0x154, r((1.0, 4.0)))
    tc.write_f32(v + 0x1A0 + idx * 4 + 0x5A0, rng.uniform(0.5, 3.0))
    tc.write_f32(v + 0x1A0 + idx * 4 + 0x590, rng.uniform(0.5, 3.0))
    tc.set_args(v, r((0, 1)), idx, r((0, 1, 2, 4, 0x103)), 0, outs[0], outs[1], outs[2])
    tc.set_stack_arg(0, outs[3])
    tc.set_fargs(r((100.0, 2500.0, 5000.0)))
    tc.set_reg(2, V0_SENTINEL)
    return tc


class TestWheelLimits0013A090(OracleTestCase):
    def test_branch_sweep_preserves_v0(self):
        rng = random.Random(0x13A090)
        for i in range(120):
            with self.subTest(case=i):
                self.assertOracleMatch("0013A090", make_case(rng), label=f"case{i}", ret_kind="int",
                                       expect_v0=V0_SENTINEL)


if __name__ == "__main__":
    unittest.main()
