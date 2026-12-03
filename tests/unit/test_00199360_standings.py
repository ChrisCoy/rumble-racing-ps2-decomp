"""Oracle tests for 00199360 (results screen): the once-per-race standings update (screen context byte 6 != 0).

Adds the finishing points and times, reorders the 24-byte records and the racer slots by finishing position (a 1..8 permutation,
the only state the update is written for: afterwards positions are 0-based) and ranks racers or two-car teams.
"""
from __future__ import annotations

import random
import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples

FN = "00199360"
RECORDS = 0x228640
TEAM_MODE = 0x228886
POINTS = 0x1EBCCF      # points per finishing position (1-based)


class TestStandings00199360(OracleTestCase):
    def test_standings_update(self):
        rng = random.Random(0x199360)
        for sp in list_samples(FN):
            for teams in (0, 1):
                for it in range(4):
                    with self.subTest(sample=sp.name, teams=teams, it=it):
                        tc = TestCase.from_sample(FN, sp.name)
                        gp = tc.st["gpr"][28] & 0xFFFFFFFF
                        ctx = tc.read_u32(gp + 0x120C)
                        tc.write_u8(ctx + 6, 1)
                        tc.write_u8(TEAM_MODE, teams)
                        tc.write_u8(gp + 0xA80, 8)
                        finish = list(range(1, 9))
                        rng.shuffle(finish)
                        for i in range(8):
                            r = RECORDS + i * 0x18
                            tc.write_u8(r + 4, finish[i])
                            # it 2: equal points after the update, the total time decides; it 3: equal times too, the slot decides
                            time = rng.randrange(3000, 20000)
                            tc.write_u32(r + 8, time)
                            tc.write_u8(r + 0x11, rng.randrange(0, 60) if it < 2 else 40 - tc.read_u8(POINTS + finish[i]))
                            tc.write_u32(r + 0x14, rng.randrange(3000, 90000) if it != 3 else 60000 - time)
                            tc.write_u8(gp + 0xA80 + i * 8 + 1, rng.randrange(0, 8))
                            tc.write_u8(gp + 0xA80 + i * 8 + 4, i // 2)
                        self.assertOracleMatch(FN, tc, label=f"{sp.stem}/{teams}/{it}", max_insns=4_000_000,
                                               must_reach=(0x1993BC, 0x1993F0))


if __name__ == "__main__":
    unittest.main()
