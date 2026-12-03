"""Oracle tests for 0013F580 (per-frame car effects: boost glow, part flames, wheel particles, smoke, backfire).

The recorded samples are AI cars at speed with the wheel timers not yet expired, so almost nothing past the
light update ran. These cases start from the samples and vary:
  o+2548 flags (1 player, 4 nitro, 0x20 / 0x8000 flame styles, 0x4000), boost meter o+2572 and body speed
  B+340 (glow ramp, boost-full sound for the human driver +198 == 1), o+116 and the class tag byte gp+2690
  (flame style 30, backfire offset 31), throttle o+320 vs the parts' last ratio (+8), NULL part emitters,
  the wheel mask o+1712, the wheel surfaces o+688 (0..19 of the 0x1EA310 table, incl. 35 gravel, 42/43 water,
  52/57 side spray, and 4 -> rooster override), their timers o+1680, the material multipliers (+40) of the
  surface materials, the per-wheel speeds/slips (o+432/448/464/1088/1096/1760/1872/1904), D_00228722 and the
  class flag byte gp+2695 (AI dust), the landing smoke inputs (o+2328, geo+172 bit 2, B+180) and B+120
  (backfire threshold), the material count gp-29692 (50: high surface materials become invalid) and dt.
  The recorded RNG state (20 lagged-Fibonacci words at gp-5456) is all even, so 00127ED0 never returns an odd
  value and the backfire never fired; the state is reseeded per case.
Not reachable: surface ids >= 20 (NULL surface record is read), material counts <= 48 (write to NULL+16), the
boost-full sound (00125B50 returns -1: sound system off in the recorded states) and the o+2612 updater
001CD740 (NULL in every recorded car).
"""
from __future__ import annotations

import random
import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples

GP = 0x001F16F0
FN = "0013F580"
SURF = 0x001EA310
MAT = 0x001E0420


def _reg(tc: TestCase, r: int) -> int:
    v = tc.st["gpr"][r]
    return (v if isinstance(v, int) else int(v, 16)) & 0xFFFFFFFF


class TestCarEffects0013F580(OracleTestCase):
    def _case(self, rng: random.Random, sample: str) -> TestCase:
        tc = TestCase.from_sample(FN, sample, ensure_vu0=True)
        o = _reg(tc, 4)
        B = tc.read_u32(o + 12)
        drv = tc.read_u32(o + 2568)
        cls = tc.read_u8(drv + 311)

        flags = 0x10000000 if rng.random() < 0.7 else 0
        for bit in (1, 4, 0x20, 0x8000, 0x4000):
            if rng.random() < 0.35:
                flags |= bit
        tc.write_u32(o + 2548, flags)
        tc.write_f32(o + 2572, rng.choice((0.1, 0.5, 0.9, 1.2, 2.5)))
        tc.write_f32(B + 340, rng.choice((0.2, 1.0, 1.5, 2.0, 3.0, 8.0)))
        tc.write_u8(drv + 198, rng.choice((1, 7)))
        tc.write_s32(o + 116, rng.choice((0, 0, 1)))
        tc.write_u8(GP + 2690 + 8 * cls, rng.choice((0, 9, 30, 31)))
        tc.write_u8(GP + 2695 + 8 * cls, rng.choice((0, 1)))
        tc.write_u8(0x00228722, rng.choice((0, 1)))
        tc.write_f32(o + 320, rng.uniform(0, 6000))
        for p in range(tc.read_s32(o + 2400)):
            part = o + 2416 + 48 * p
            tc.write_f32(part + 8, rng.uniform(0, 1.2))
            if rng.random() < 0.1:
                tc.write_u32(part, 0)
            if rng.random() < 0.1:
                tc.write_u32(part + 4, 0)

        tc.write_u8(o + 1712, rng.randrange(16))
        for i in range(4):
            tc.write_s32(o + 688 + 4 * i, rng.choice((0, 1, 3, 4, 5, 6, 9, 10, 11, 19, rng.randrange(20))))
            tc.write_f32(o + 1680 + 4 * i, rng.choice((0.0, 0.005, 0.5)))
            for off, lo, hi in ((432, -3, 12), (448, 0, 2), (464, 0.5, 3), (1760, -1, 2), (1872, 0, 1.5),
                                (1904, 0, 3)):
                tc.write_f32(o + off + 4 * i, rng.uniform(lo, hi))
            tc.write_f32(o + 1088 + 16 * i, rng.uniform(-2, 2))
            tc.write_f32(o + 1096 + 16 * i, rng.uniform(-8, 8))
        for s in range(20):
            m = tc.read_s32(SURF + 20 * s)
            if 0 <= m < 64 and rng.random() < 0.5:
                tc.write_f32(MAT + 128 * m + 40, rng.choice((0.0, 0.0, 0.5, 1.0)))
        tc.write_f32(o + 2328, rng.choice((0.0, 1.0)))
        geo = tc.read_u32(o + 16)
        tc.write_u32(geo + 172, tc.read_u32(geo + 172) ^ (2 if rng.random() < 0.5 else 0))
        tc.write_f32(B + 180, rng.choice((0.5, 0.9)))
        tc.write_f32(B + 120, rng.choice((5.0, 13.0, 20.0)))
        for k in range(20):
            tc.write_u32(GP - 5456 + 4 * k, rng.getrandbits(32))
        if rng.random() < 0.15:
            tc.write_s32(GP - 29692, 50)
        tc.set_reg(5, rng.choice((1, 1, 1, 0)))
        tc.set_fargs(rng.choice((1 / 60, 1 / 30, 0.01)))
        return tc

    def test_variants(self):
        rng = random.Random(0x13F580)
        samples = [sp.name for sp in list_samples(FN)]
        ran = 0
        for i in range(200):
            sample = samples[i % len(samples)]
            with self.subTest(i=i, sample=sample):
                tc = self._case(rng, sample)
                try:
                    self.assertOracleMatch(FN, tc, label=f"{i}:{sample}", ret_kind="void")
                    ran += 1
                except AssertionError as e:
                    if "original ELF failed to execute" in str(e):
                        continue
                    raise
        self.assertGreater(ran, 150)


if __name__ == "__main__":
    unittest.main()
