"""Oracle tests for 00160E40 (9 rotated reflection passes + 2 extra layers drawn through 0012DF70).

The recorded samples always find the render-state "dirty" bytes (+0x40/+0x90/+0x130/+0x220/+0x270/+0xE0) already
at 1, so the "flag != 1 -> set it and re-mark the mask" branches never run. These cases start from the recorded
samples and randomise those bytes, the frame counter (parity selects the model tables) and the rotation step.
"""
from __future__ import annotations

import random
import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples

GP = 0x001F16F0
FN = "00160E40"
FLAG_OFFS = (0x40, 0x90, 0x130, 0x220, 0x270, 0xE0)


class TestReflectionPasses00160E40(OracleTestCase):
    def test_dirty_flags_and_frames(self):
        rng = random.Random(0x160E40)
        samples = [sp.name for sp in list_samples(FN)]
        ran = 0
        for i in range(24):
            for sample in samples:
                tc = TestCase.from_sample(FN, sample, ensure_vu0=True)
                rs = tc.read_u32(GP - 0x7B50)
                for off in FLAG_OFFS:
                    tc.write_u8(rs + off, rng.choice((0, 1, 1, 2)))
                frame = tc.read_u32(GP - 0x236C)
                tc.write_u32(GP - 0x236C, (frame + rng.randrange(4)) & 0xFFFFFFFF)
                tc.write_f32(GP + 0x5E4, rng.uniform(-0.8, 0.8))
                with self.subTest(i=i, sample=sample):
                    try:
                        self.assertOracleMatch(FN, tc, label=f"{i}:{sample}", ret_kind="void")
                        ran += 1
                    except AssertionError as e:
                        if "original ELF failed to execute" in str(e):
                            continue   # s000 needs VU0 microcode the sample did not capture
                        raise
        self.assertGreater(ran, 24)


if __name__ == "__main__":
    unittest.main()
