"""Oracle tests for 0013A6D0 (per-frame car chassis: suspension, tyre contact / grip, slip forces, yaw assist).

The recorded samples are cars driving on flat track with all four wheels down, flags 0 and ordinary speeds, so
the launch / wheelie pushes, the class 35 boost wobble, the slip-angle and lateral-limit branches, the rear
wheel stability term, engine pitch and the landing dust barely ran. These cases start from the samples and vary:
  o+116 and o+2548 flags (0x800 / 0x20 pushes, 4 / 0x10 / 0x2000 grip scale, 0x10000, 1 player, 0x400,
  0x08000000), o+400 / o+364, the pre-zeroing o+1712 byte, the class tag byte gp+2690 (35 wobble, 31), the boost
  meters o+2572 / o+2576, the body speed B+340 (speed ramps, wobble and yaw thresholds), B+148 / o+1704 signs,
  the wheel skip flags o+640, the wheel heights o+1456 (contact depth: airborne, compressed, bottomed out), the
  suspension travel o+1904 / o+464, the body linear and angular velocity B+96 / B+128 (slip values), the
  lateral limits o+404 / o+408, o+340 / o+372 / o+392 / o+336, the grip o+2544 (<0, partial, full), o+1708,
  o+28 flags (0x100000 early exit, 0x02000000 no damping), the geometry s16s geo+160 / geo+240, the dust gate
  gp+13356 and dt. $f26 is set to a known value (it is read before being set on one rear-wheel path). Extra
  modes: a stationary car (tiny slips: the |slip| <= 0.3125 lateral / longitudinal branches), a slam (every
  wheel bottomed out: contact push), tilted contact planes (the atan side of the tyre circle, rejected layers),
  surface ids (grip table, 7 / 18 flags) and a random geometry normal geo+144 (yaw assist dot test).
Not reachable: the landing dust (00162670 -> 00134BB0 -> 00131150 crashes the original in the harness: write
to FFFFFFF0 at 00121624), the c == 0 / up < 0 / up == 0 arms of the tyre-circle atan (the layer was already
rejected for up < 0.307) and exact-zero slip denominators.
"""
from __future__ import annotations

import random
import struct
import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples

GP = 0x001F16F0
FN = "0013A6D0"


def _reg(tc: TestCase, r: int) -> int:
    v = tc.st["gpr"][r]
    return (v if isinstance(v, int) else int(v, 16)) & 0xFFFFFFFF


class TestCarChassis0013A6D0(OracleTestCase):
    def _case(self, rng: random.Random, sample: str) -> TestCase:
        tc = TestCase.from_sample(FN, sample, ensure_vu0=True)
        o = _reg(tc, 4)
        B = tc.read_u32(o + 12)
        drv = tc.read_u32(o + 2568)
        cls = tc.read_u8(drv + 311)
        geo = tc.read_u32(o + 16)

        flags = tc.read_u32(o + 2548) & ~0x0801_2C35
        for bit in (0x800, 0x20, 4, 0x10, 0x2000, 0x10000, 1, 0x400, 0x08000000):
            if rng.random() < 0.25:
                flags |= bit
        tc.write_u32(o + 2548, flags)
        tc.write_s32(o + 116, rng.choice((0, 0, 1)))
        tc.write_f32(o + 400, rng.choice((0.0, rng.uniform(-3, 3))))
        tc.write_f32(o + 364, rng.uniform(0, 2))
        tc.write_u8(o + 1712, rng.choice((0, 15, 15, 3)))
        tc.write_u8(GP + 2690 + 8 * cls, rng.choice((0, 0, 35, 35, 31)))
        tc.write_f32(o + 2572, rng.choice((0.02, 0.1, 0.11, 0.3, 0.45, rng.uniform(0, 0.6))))
        tc.write_f32(o + 2576, rng.choice((0.5, 0.92, 0.96, 0.99, 1.0, rng.uniform(0.85, 1.0))))
        spd = rng.choice((None, 0.0, -0.5, 0.5, 1.0, 2.0, 3.0, 4.0, 8.0, 12.0, 20.0))
        if spd is not None:
            tc.write_f32(B + 340, spd)
        tc.write_f32(B + 148, rng.uniform(-1, 1))
        tc.write_f32(o + 1704, rng.uniform(-1, 1))
        if rng.random() < 0.5:
            tc.write_f32(B + 120, rng.choice((1.0, 3.0, 4.0, 10.0, -5.0)))
        for i in range(4):
            if rng.random() < 0.1:
                tc.write_u16(o + 640 + 2 * i, 1)
            if rng.random() < 0.2:
                tc.write_u8(o + 641 + 2 * i, rng.choice((0, 1)))
            if rng.random() < 0.6:
                y = o + 1456 + 64 * i + 4
                tc.write_f32(y, tc.read_f32(y) + rng.choice((-0.6, -0.3, -0.1, 0.1, 0.3, 1.0, 3.0)))
            if rng.random() < 0.3:
                tc.write_f32(o + 464 + 4 * i, rng.uniform(0.1, 1.0))
            if rng.random() < 0.3:
                tc.write_f32(o + 1904 + 4 * i, rng.uniform(0.0, 1.0))
        for k in range(3):
            if rng.random() < 0.5:
                tc.write_f32(B + 96 + 4 * k, tc.read_f32(B + 96 + 4 * k) + rng.uniform(-8, 8))
            if rng.random() < 0.4:
                tc.write_f32(B + 128 + 4 * k, rng.uniform(-3, 3))
        mode = rng.random()
        if mode < 0.15:
            # stationary: tiny slip velocities
            for k in range(3):
                tc.write_f32(B + 96 + 4 * k, rng.uniform(-0.05, 0.05))
                tc.write_f32(B + 128 + 4 * k, 0.0)
        elif mode < 0.3:
            # slam: every wheel bottoms out (contact push / dust)
            for i in range(4):
                y = o + 1456 + 64 * i + 4
                tc.write_f32(y, tc.read_f32(y) - rng.uniform(1.0, 2.5))
                tc.write_f32(o + 1904 + 4 * i, rng.uniform(0.0, 0.2))
        for i in range(4):
            for lay in range(2):
                pl = o + 704 + 64 * lay + 16 * i
                r = rng.random()
                if r < 0.15:
                    tc.write_f32(pl, rng.uniform(-0.9, 0.9))
                elif r < 0.22:
                    tc.write_f32(pl + 4, rng.uniform(-0.2, 0.3))
            if rng.random() < 0.4:
                surf = tc.read_u32(o + 592 + 8 * i + 4 * rng.randrange(2))
                if surf:
                    tc.write_u8(surf + 11, rng.choice((0, 1, 2, 7, 9, 12, 13, 16, 18, rng.randrange(20))))
        if geo and rng.random() < 0.4:
            n = [rng.uniform(-1, 1) for _ in range(3)]
            for k in range(3):
                tc.write_f32(geo + 144 + 4 * k, n[k] * 0.6)
                tc.write_f32(geo + 128 + 4 * k, tc.read_f32(B + 208 + 4 * k) + rng.uniform(-2, 2))
        tc.write_f32(o + 404, rng.choice((0.0, rng.uniform(0.5, 50))))
        tc.write_f32(o + 408, rng.choice((0.0, rng.uniform(0.5, 50))))
        tc.write_f32(o + 340, rng.choice((0.0, rng.uniform(0.5, 8))))
        tc.write_f32(o + 372, rng.uniform(-2, 2))
        tc.write_f32(o + 320, rng.uniform(0, 6000))
        tc.write_u8(o + 336, rng.choice((0, 1, 2, 3)))
        tc.write_f32(o + 2544, rng.choice((-0.5, 0.0, 0.1, 0.5, 1.0, 1.0)))
        tc.write_f32(o + 1708, rng.choice((0.0, 0.1, 0.5)))
        tc.write_u32(o + 28, tc.read_u32(o + 28) & ~0x0210_0000
                     | rng.choice((0, 0, 0, 0x100000, 0x02000000)))
        if geo:
            tc.write_u16(geo + 160, rng.choice((0, 1)))
            tc.write_u16(geo + 240, rng.choice((0, 0, 0, 1)))
        tc.write_u32(GP + 13356, rng.choice((0, 10, 100)))
        tc.st["fpr"][26] = struct.unpack("<I", struct.pack("<f", rng.uniform(-2, 2)))[0]
        tc.set_fargs(rng.choice((1 / 60, 1 / 30, 0.01)))
        return tc

    def test_variants(self):
        rng = random.Random(0x13A6D0)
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
        self.assertGreater(ran, 120)


if __name__ == "__main__":
    unittest.main()
