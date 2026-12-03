"""Oracle tests for 0012C290 (append a DMA REF packet and relink the chain).

No sampled sweep covers it (the candidate has the $v0-preserving empty asm, so the text filter drops it). The C must:
  * build the 16-byte REF tag (qwc | 0x30000000, src, 0, 0) at the write pointer and advance it by 32,
  * copy the previous chain tag behind it (+16 further on when the flag word is exactly 1),
  * overwrite the old tag with NEXT (0x20000000, new packet), store the new chain pointer and set the flag to 1,
  * leave $v0 untouched (0012C290 never writes it and the naked caller 001718F0 returns whatever $v0 held).
"""
from __future__ import annotations

import random
import unittest

from tests.oracle import GP_BASE, OracleTestCase, TestCase, list_samples

FN = "0012C290"
CTX_SLOT = -0x7C3C


class TestDmaRefPacket0012C290(OracleTestCase):
    def _case(self, rng: random.Random, flag: int, src: int, qwc: int) -> TestCase:
        tc = TestCase.synthetic()
        base = tc.alloc(0x2B160, align=16, guard=16)
        ctx = tc.alloc(16, align=16, guard=16)
        buf = tc.alloc(0x200, align=16, guard=16, fill=0x5A)
        ptr_cell = tc.alloc(16, align=16, guard=16)
        flag_cell = tc.alloc(16, align=16, guard=16)
        chain = tc.alloc(64, align=16, guard=16)
        for k in range(16):
            tc.write_u32(chain + 4 * k, rng.getrandbits(32))
        tc.write_u32(GP_BASE + CTX_SLOT, ctx)
        tc.write_u32(ctx + 8, base)
        tc.write_u32(base + 0x2B144, buf)
        tc.write_u32(base + 0x2B114, ptr_cell)
        tc.write_u32(base + 0x2B118, flag_cell)
        tc.write_u32(ptr_cell, chain)
        tc.write_u32(flag_cell, flag)
        tc.set_args(src, qwc)
        tc.set_reg64(2, 0x1234567890ABCDEF)   # $v0 must survive
        return tc

    def test_flag_and_operand_variants(self):
        rng = random.Random(0x12C290)
        qwcs = [0, 1, 3, 0xFFFF, 0x12345, 0x0FFFFFFF, 0x10000000, 0x30000000, 0xFFFFFFFF]
        srcs = [0, 0x10, 0x01234560, 0x1FFFFFF0, 0x80000000, 0xFFFFFFFF]
        for flag in (0, 1, 2, 0xFFFFFFFF):
            for qwc in qwcs:
                src = rng.choice(srcs)
                with self.subTest(flag=flag, qwc=qwc, src=src):
                    self.assertOracleMatch(FN, self._case(rng, flag, src, qwc), label=f"{flag:X}/{qwc:X}/{src:X}",
                                           ret_kind="void", check_v0_even_if_void=True,
                                           must_reach=(0x12C2F4,) + ((0x12C2F0,) if flag == 1 else ()))

    def test_recorded_samples(self):
        for sp in list_samples(FN):
            with self.subTest(sample=sp.name):
                tc = TestCase.from_sample(FN, sp.name)
                self.assertOracleMatch(FN, tc, label=sp.stem, ret_kind="void", check_v0_even_if_void=True)


if __name__ == "__main__":
    unittest.main()
