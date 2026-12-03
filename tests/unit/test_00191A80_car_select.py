"""Oracle tests for 00191A80 (car / colour selection screen frame: carousel slide, panel draw, pad input).

The two recorded samples are one idle single-viewport frame (no buttons, no slide, grid state 0), so the init
frame, the slides, the split-screen panel, the stats bars, the locked-car spin and every input handler never
ran. These cases start from the samples and vary (m = *(gp+4620), which also holds the pad block read by
00189090: buttons m+228+4*pad, last press time m+236+4*pad, clock gp+3016):
  the init / redraw flags m+6 / m+7, the screen codes m+2 / m+4 (1200), the phase m+1120 and viewport count
  m+1121 with the player count D_0022871A (1 or 2: split screen), per player the slide speed m+1984 and
  offset m+1986 (+-91 / 107 ends), the slide latch m+1990, the grid state m+1992 (0, -1, 1..7, 100), the car
  m+1932 (0..35, class edges 11 / 14 / 18 / 22 / 34) and colour m+1934, the spin timers m+1940 / m+1952
  (15000), the unlock table D_00228742 (locked car: spin + sprite queue), the grid options m+2587..2589, the track D_0022871B (6 / 14), gp+4868 and the pad buttons
  (0x2000 / 0x8000 slides, 0x1000 / 0x4000 colour, 0x40 accept, 0x10 back, 0x80 / 0x20 fill, 8 / 4 class).
Not reachable: the init frame (m+6) and every path that loads a car not resident in the recorded state
(001A55F0 -> the asset chunk walker 00169FC0 spins on an unloaded buffer: those cases are skipped as "original
ELF failed to execute"; this takes in every pad handler that fires: slides, colour change, accept, back, fill
and class jumps, which load models / sound through it), and car ids >= 36 (the class pick then keeps the stale $s0; the tables end at 35).
"""
from __future__ import annotations

import random
import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples

GP = 0x001F16F0
FN = "00191A80"
NPL = 0x0022871A
TRACK = 0x0022871B
UNLOCK = 0x00228742
BUTTONS = (0, 0, 0x2000, 0x8000, 0x1000, 0x4000, 0x40, 0x40, 0x10, 0x80, 0x20, 8, 4)


class TestCarSelect00191A80(OracleTestCase):
    def _case(self, rng: random.Random, sample: str) -> TestCase:
        tc = TestCase.from_sample(FN, sample, ensure_vu0=True)
        m = tc.read_u32(GP + 4620)
        npl = rng.choice((1, 1, 2))
        tc.write_u8(NPL, npl)
        tc.write_u8(TRACK, rng.choice((0, 3, 6, 14)))
        tc.write_u8(m + 6, 0)
        tc.write_u8(m + 7, rng.choice((0, 0, 1)))
        tc.write_s16(m + 2, rng.choice((0, 1200)))
        tc.write_s16(m + 4, rng.choice((0, 0, 1200)))
        tc.write_u8(m + 1120, rng.choice((0, 1, 1)))
        tc.write_u8(m + 1121, rng.choice((1, npl)))
        tc.write_s16(GP + 4868, rng.choice((-1, 0)))
        for k in (2587, 2588, 2589):
            tc.write_u8(m + k, rng.choice((0, 1, 2, 3)))
        tc.write_u32(GP + 3016, 100000)
        for p in range(2):
            tc.write_u8(m + 1984 + p, rng.choice((0, 0, 8, 0xF8, 30, 0xE2)) & 0xFF)
            tc.write_s16(m + 1986 + 2 * p, rng.choice((0, -5, -90, -100, 5, 90, 120)))
            tc.write_u8(m + 1990 + p, rng.choice((0, 1)))
            tc.write_u8(m + 1992 + p, rng.choice((0, 0, 0xFF, 1, 3, 7, 100)))
            tc.write_u8(m + 1932 + p, rng.choice((0, 1, 2, 10, 11, 13, 14, 17, 18, 21, 22, 33, 34, 35,
                                                   rng.randrange(36))))
            tc.write_u8(m + 1934 + p, rng.randrange(3))
            tc.write_s32(m + 1940 + 4 * p, rng.choice((0, 15000, 15000)))
            tc.write_s32(m + 1952 + 4 * p, rng.choice((0, 5000, 15000)))
            tc.write_u32(m + 228 + 4 * p, rng.choice(BUTTONS))
            tc.write_u32(m + 236 + 4 * p, 0)
        if rng.random() < 0.5:
            # car unlock table D_00228742[3 * car + colour]: lock / unlock the players' picks
            for p in range(2):
                car, col = tc.read_u8(m + 1932 + p), tc.read_u8(m + 1934 + p)
                tc.write_u8(UNLOCK + 3 * car + col, rng.choice((0, 1)))
        return tc

    def test_variants(self):
        rng = random.Random(0x191A80)
        samples = [sp.name for sp in list_samples(FN)]
        ran = 0
        for i in range(300):
            sample = samples[i % len(samples)]
            with self.subTest(i=i, sample=sample):
                tc = self._case(rng, sample)
                try:
                    self.assertOracleMatch(FN, tc, label=f"{i}:{sample}", ret_kind="void", max_insns=4_000_000)
                    ran += 1
                except AssertionError as e:
                    if "original ELF failed to execute" in str(e):
                        continue
                    raise
        self.assertGreater(ran, 120)


if __name__ == "__main__":
    unittest.main()
