"""Oracle tests for 00158E00 (AI floating object update: wander, hover, waypoint steering, torques).

The three recorded samples are one object cruising next to its waypoint with flags 0, so the scripted path
(o+216 & 2), the hold / burst modes (flags 1, 4, 8, 0x10), the far-behind teleport, ground contact, the
leaderless table fallbacks and the timer reloads barely ran. These cases start from the samples and vary:
  o+216 flags, o+200 / o+176 / o+180 (wander init vs zero pitch / yaw), the timers o+168 / o+172 / o+196 /
  o+212 (expire this frame or not), o+164 / o+204, the body position (0..16 units off: teleport and obstacle
  probes) and momentum, the waypoint leader slot (NULL -> track-ref fallbacks), the surface classes of the
  contact pair (bits 7..10 of +14), M+416 bit 0x08000000, the race timer gp+3016 (hull push needs >= 3600),
  the leader's speed (< 1.877 cruise branch), the reference object's position (ground probe miss -> 00153E40)
  and dt. Scripted cases install the game's path sampler callback 001585A0 (what the sampler constructor
  00158820 stores at +72; the recorded samplers have none). Some cases replace the wall grid with the
  synthetic one from the 0015ADB0 test, with a wall across the body -> probe segment (avoidance branch).
Not reachable: the "probe 1.875 ahead" branch (it tests the length of a vector normalised just before).
"""
from __future__ import annotations

import math
import random
import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples
from tests.unit.test_0015ADB0_chase_camera import _terrain

GP = 0x001F16F0
FN = "00158E00"
SAMPLER_CB = 0x001585A0


def _reg(tc: TestCase, r: int) -> int:
    v = tc.st["gpr"][r]
    return (v if isinstance(v, int) else int(v, 16)) & 0xFFFFFFFF


class TestDroneUpdate00158E00(OracleTestCase):
    def _case(self, rng: random.Random, sample: str) -> TestCase:
        tc = TestCase.from_sample(FN, sample, ensure_vu0=True)
        o = _reg(tc, 4)
        idx = tc.read_s32(o + 64)
        B = tc.read_u32(o + 132)
        M = tc.read_u32(o + 136)

        flags = rng.choice((0, 0, 1, 1 | 8, 4, 0x10, 1 | 4, 0x14, 2, 2, 1 | 0x10, 1 | 4 | 0x10))
        tc.write_u32(o + 216, flags)
        if flags & 2:
            slot = _reg(tc, 5)
            k = tc.read_s32(GP + 1256 + 4 * slot)
            if k >= 0 and rng.random() < 0.8:
                smp = tc.read_u32(GP + 1360 + slot * 48 + 4 * k)
                tc.write_u32(smp + 72, SAMPLER_CB)
                tc.write_u32(smp + 64, idx)
                tc.write_u32(smp, rng.choice((0, 1, 1, 1)))
        tc.write_u32(o + 200, rng.choice((0, 1, 1)))
        for off in (176, 180):
            tc.write_f32(o + off, rng.choice((0.0, rng.uniform(-3, 3))))
        for off in (168, 172, 196, 212):
            tc.write_f32(o + off, rng.choice((rng.uniform(-0.1, 0.02), rng.uniform(0.5, 4))))
        tc.write_u32(o + 164, rng.choice((0, 1)))
        tc.write_f32(o + 204, rng.uniform(1.0, 2.6))
        tc.write_f32(o + 208, rng.uniform(-0.3, 0.3))

        d = rng.choice((0.0, 0.5, 2.0, 6.0, 12.0, 16.0))
        a = rng.uniform(0, 2 * math.pi)
        tc.write_f32(B + 208, tc.read_f32(B + 208) + d * math.cos(a))
        tc.write_f32(B + 212, tc.read_f32(B + 212) + rng.uniform(-1.0, 1.0))
        tc.write_f32(B + 216, tc.read_f32(B + 216) + d * math.sin(a))
        for k in range(3):
            tc.write_f32(B + 96 + 4 * k, rng.uniform(-3, 3))

        if rng.random() < 0.25:
            tc.write_u32(GP + 1456 + 4 + idx * 20, 0)
        lead = tc.read_u32(GP + 1456 + 4 + idx * 20)
        if rng.random() < 0.3:
            spd = rng.uniform(0.0, 3.0)
            if lead:
                tc.write_f32(tc.read_u32(lead + 12) + 340, spd)
            tc.write_f32(tc.read_u32(GP + 1456 + idx * 20) + 216, spd)
        if rng.random() < 0.15:
            w = tc.read_u32(o)
            tc.write_f32(w + 752, tc.read_f32(w + 752) + rng.choice((-1, 1)) * rng.uniform(500, 2000))
            tc.write_u32(w + 1468, 0)
        if (flags & 1) and rng.random() < 0.5:
            # sit about o+204 behind the target along its side axis (flag 4 / flag 2 triggers)
            P = tc.read_u32(GP + 1456 + 8 + idx * 20)
            sx, sz = tc.read_f32(P + 32), tc.read_f32(P + 40)
            n = math.hypot(sx, sz) or 1.0
            r = tc.read_f32(o + 204) + rng.uniform(-0.5, 0.05)
            tc.write_f32(B + 208, tc.read_f32(P + 48) - r * sx / n)
            tc.write_f32(B + 216, tc.read_f32(P + 56) - r * sz / n)
        if rng.random() < 0.3:
            bx, bz = tc.read_f32(B + 208), tc.read_f32(B + 216)
            tgt = tc.read_u32(GP + 1456 + 8 + idx * 20) + 48
            tx, tz = tc.read_f32(tgt), tc.read_f32(tgt + 8)
            _terrain(tc, rng, math.floor(bx) - 8, math.floor(bz) - 8, rng.randrange(0, 4), cross=(bx, bz, tx, tz))
        c0 = tc.read_u32(tc.read_u32(M + 12))
        if c0 and rng.random() < 0.6:
            v = tc.read_u8(c0 + 14) | tc.read_u8(c0 + 15) << 8
            tc.write_u16(c0 + 14, (v & ~(15 << 7)) | (rng.randrange(16) << 7))
        if lead and tc.read_u32(lead + 16):
            c1 = tc.read_u32(tc.read_u32(tc.read_u32(lead + 16) + 12))
            if c1 and rng.random() < 0.6:
                v = tc.read_u8(c1 + 14) | tc.read_u8(c1 + 15) << 8
                tc.write_u16(c1 + 14, (v & ~(15 << 7)) | (rng.randrange(16) << 7))
        if rng.random() < 0.3:
            tc.write_u32(M + 416, tc.read_u32(M + 416) ^ 0x08000000)
        tc.write_s32(GP + 3016, rng.choice((0, 3599, 3600, 226561)))
        tc.set_fargs(rng.choice((1 / 60, 1 / 30, 0.005, 0.05)))
        return tc

    def test_variants(self):
        rng = random.Random(0x158E00)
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
