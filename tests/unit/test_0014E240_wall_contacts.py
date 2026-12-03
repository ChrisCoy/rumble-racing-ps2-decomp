"""Oracle tests for 0014E240 (wall / kerb contact solver).

The recorded samples are cars brushing one or two nearly parallel barrier segments, so the corner path (two
segments sharing an end point), the top / bottom edge pushes (contacts above seg+52 / below seg+56) and the
low-speed branches never ran. These cases keep the sample's world (terrain probe 00162670, vertex table at
*(gp+2080)) and synthesise everything the solver reads:

  $vf20..$vf27  the 8 body contact points (hidden register contract), around the sample's body centre
  segments      1-3 segments of random direction / plane sign / distances (+0..+28) and top/bottom extents
                (+52/+56: 32 like the game, or small so contacts poke out); their end points overwrite entries
                of the vertex table; for n == 2 the second segment is parallel, at an angle, or shares an end
                point (corner) with the first
  f12 / vel / angvel / accumulator (pre-filled count and max penetration)
Not reachable: none known besides dead delay-slot copies.
"""
from __future__ import annotations

import math
import random
import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples

GP = 0x001F16F0
FN = "0014E240"


def _reg(tc: TestCase, r: int) -> int:
    v = tc.st["gpr"][r]
    return (v if isinstance(v, int) else int(v, 16)) & 0xFFFFFFFF


class TestWallContacts0014E240(OracleTestCase):
    def _case(self, rng: random.Random, sample: str) -> TestCase:
        tc = TestCase.from_sample(FN, sample, ensure_vu0=True)
        segs, c = _reg(tc, 5), _reg(tc, 7)
        cx, cy, cz = (tc.read_f32(c + 4 * k) for k in range(3))
        vtab = tc.read_u32(GP + 2080)
        base = tc.read_u8(tc.read_u32(segs + 48)) | tc.read_u8(tc.read_u32(segs + 48) + 1) << 8

        def vertex(slot: int, x: float, y: float, z: float) -> int:
            idx = base + slot
            for k, v in enumerate((x, y, z, 1.0)):
                tc.write_f32(vtab + 16 * idx + 4 * k, v)
            return idx

        n = rng.choice((1, 2, 2, 2, 3))
        mode = rng.choice(("parallel", "angle", "corner", "corner"))
        ang = rng.uniform(0, 2 * math.pi)
        dist = rng.uniform(-1.5, 1.5)
        slot = 0
        prev_end = None
        for i in range(n):
            a = ang if (i == 0 or mode == "parallel") else ang + rng.uniform(0.7, 2.4) * rng.choice((-1, 1))
            dx, dz = math.cos(a), math.sin(a)
            nx, nz = -dz, dx
            off = dist if i == 0 else dist + (rng.uniform(-0.3, 0.3) if mode == "parallel" else 0.0)
            if i == 1 and mode == "corner" and prev_end is not None:
                p = prev_end
            else:
                mx, mz = cx + nx * off + dx * rng.uniform(-2, 2), cz + nz * off + dz * rng.uniform(-2, 2)
                h = rng.uniform(0.5, 3.0)
                p = (mx - dx * h, cy + rng.uniform(-1.0, 0.6), mz - dz * h)
            ln = rng.uniform(1.0, 5.0) * rng.choice((-1, 1))
            q = (p[0] + dx * ln, cy + rng.uniform(-1.0, 0.6), p[2] + dz * ln)
            ip = vertex(slot, *p)
            iq = vertex(slot + 1, *q)
            slot += 2
            order = (ip, iq) if rng.random() < 0.5 else (iq, ip)
            prev_end = q if order[1] == iq or rng.random() < 0.5 else p
            if i == 0 and mode == "corner":
                prev_end = rng.choice((p, q))
            idxs = tc.alloc(8, align=4)
            tc.write_u16(idxs, order[0])
            tc.write_u16(idxs + 2, order[1])
            s = segs + 64 * i
            sign = rng.choice((-1, 1))
            for k in range(8):
                tc.write_f32(s + 4 * k, rng.uniform(-0.6, 0.6))
            for k, v in enumerate((nx * sign, 0.0, nz * sign, rng.uniform(-1, 1))):
                tc.write_f32(s + 32 + 4 * k, v)
            tc.write_u32(s + 48, idxs)
            tc.write_f32(s + 52, rng.choice((32.0, 32.0, rng.uniform(0.0, 1.2))))
            tc.write_f32(s + 56, rng.choice((32.0, 32.0, rng.uniform(0.0, 1.2))))
        tc.set_reg(6, n)

        yaw = rng.uniform(0, 2 * math.pi)
        for j in range(8):
            lx, lz = (1.0 if j & 1 else -1.0) * rng.uniform(0.6, 1.2), (1.0 if j & 2 else -1.0) * rng.uniform(1, 2.4)
            px = cx + lx * math.cos(yaw) - lz * math.sin(yaw)
            pz = cz + lx * math.sin(yaw) + lz * math.cos(yaw)
            tc.set_vf(20 + j, px, cy + rng.uniform(-1.6, 1.6), pz, 1.0)

        vel = _reg(tc, 9)
        spd = rng.choice((0.0, 0.2, 1.0, 3.0, 5.0, 8.0, 20.0))
        va = rng.uniform(0, 2 * math.pi)
        for k, v in enumerate((spd * math.cos(va), rng.uniform(-1, 1), spd * math.sin(va), 0.0)):
            tc.write_f32(vel + 4 * k, v)
        av = _reg(tc, 10)
        for k in range(4):
            tc.write_f32(av + 4 * k, rng.uniform(-2, 2) if k < 3 else 0.0)
        acc = _reg(tc, 4)
        pre = rng.random() < 0.3
        for k in range(8):
            tc.write_f32(acc + 4 * k, rng.uniform(-1, 1) if pre else 0.0)
        tc.write_s16(acc + 32, rng.randrange(0, 3) if pre else 0)
        tc.write_f32(acc + 36, rng.choice((0.0, 0.01, 0.3)))
        tc.write_u32(acc + 44, rng.choice((0, 0x10)))
        tc.set_fargs(cy + rng.uniform(-2.0, 2.0))
        return tc

    def test_variants(self):
        rng = random.Random(0x14E240)
        samples = [sp.name for sp in list_samples(FN)]
        ran = 0
        for i in range(160):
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
