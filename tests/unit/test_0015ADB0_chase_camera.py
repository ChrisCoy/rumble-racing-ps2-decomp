"""Oracle tests for 0015ADB0 (chase-camera follow-point integrator, obj->fn20 of 0015BB90 objects).

The recorded samples all use one configuration (follow bit set, blend == 1, unlocked target, camera at a mid
distance, no obstacle next to the vehicle), so most branches never run. These cases start from the samples and vary:
  obj+0xC6 flags (bit 0 follow, bit 1 clamp-to-direction), obj+0xC8 blend, obj+0xC4 frame row,
  A+28 "locked" bit and A->shape (+96/+104 radius, small -> 001534A0), C (desired offset; short -> 00162E20),
  the camera distance to the target (near / mid / far clamps),
  a synthetic terrain grid around the target (00162E20 walks it; the samples only captured part of the real one),
  and a synthetic obstacle at vehicle+240 (type byte +198, surface class 31/32 via gp+0xA82) that 00157080 tests
  as a capsule against the vehicle sphere (push / gain branch).
"""
from __future__ import annotations

import math
import random
import struct
import unittest

from tests.oracle import OracleTestCase, TestCase, list_samples

GP = 0x001F16F0
FN = "0015ADB0"
SURF_IDX = 5


def _a0(tc: TestCase) -> int:
    g = tc.st["gpr"][4]
    return (g if isinstance(g, int) else int(g, 16)) & 0xFFFFFFFF


def _vec(tc: TestCase, addr: int) -> list[float]:
    return [tc.read_f32(addr + 4 * k) for k in range(4)]


def _terrain(tc: TestCase, rng: random.Random, ox: float, oz: float, n_walls: int, grid: int = 16,
             cross: tuple[float, float, float, float] | None = None) -> None:
    """World layout as in test_00163400 (gp+0x7CC -> +12), with its origin at (ox, oz).
    cross = (x0, z0, x1, z1) world segment that gets a wall across its midpoint (00162E20 hit)."""
    verts, walls = [], []
    if cross is not None:
        mx, mz = 0.5 * (cross[0] + cross[2]) - ox, 0.5 * (cross[1] + cross[3]) - oz
        dx, dz = cross[2] - cross[0], cross[3] - cross[1]
        n = math.hypot(dx, dz) or 1.0
        px, pz = -dz / n * 1.5, dx / n * 1.5
        verts += [(mx - px, rng.uniform(-2, 0), mz - pz), (mx + px, rng.uniform(3, 6), mz + pz)]
        walls.append((0, 1, rng.randrange(256), rng.randrange(16)))
    for _ in range(n_walls):
        x0, z0 = rng.uniform(1, grid - 1), rng.uniform(1, grid - 1)
        a, ln = rng.uniform(0, 2 * math.pi), rng.uniform(0.5, 4.0)
        x1 = min(max(x0 + ln * math.cos(a), 0.1), grid - 0.1)
        z1 = min(max(z0 + ln * math.sin(a), 0.1), grid - 0.1)
        verts += [(x0, rng.uniform(-1, 4), z0), (x1, rng.uniform(-1, 4), z1)]
        walls.append((len(verts) - 2, len(verts) - 1, rng.randrange(256), rng.randrange(16)))
    vbuf = tc.alloc_bytes(b"".join(struct.pack("<4f", x + ox, y, z + oz, 1.0) for x, y, z in verts) or bytes(16))
    pbuf = tc.alloc_bytes(b"".join(struct.pack("<HHBBBBBB", i0, i1, 0, 0, h, 0, m, 0)
                                   for i0, i1, h, m in walls) or bytes(8))
    cells: dict[int, list[int]] = {}
    for k, (i0, i1, _, _) in enumerate(walls):
        (xa, _, za), (xb, _, zb) = verts[i0], verts[i1]
        for gz in range(int(min(za, zb)), int(max(za, zb)) + 1):
            for gx in range(int(min(xa, xb)), int(max(xa, xb)) + 1):
                cells.setdefault(gz * grid + gx, []).append(k)
    world = tc.alloc(80 + 4 * grid * grid, align=16)
    tc.write_u16(world + 16, grid)
    tc.write_u16(world + 18, grid)
    tc.write_f32(world + 32, ox)
    tc.write_f32(world + 40, oz)
    tc.write_u32(world + 64, vbuf)
    tc.write_u32(world + 76, pbuf)
    for ci, ids in cells.items():
        blob = struct.pack("<BB", 0, len(ids)) + struct.pack(f"<{len(ids)}H", *ids)
        tc.write_u32(world + 80 + 4 * ci, tc.alloc_bytes(blob, align=4))
    holder = tc.alloc(16, align=16)
    tc.write_u32(holder + 12, world)
    tc.write_u32(GP + 0x7CC, holder)


def _obstacle(tc: TestCase, rng: random.Random, veh: int) -> None:
    kind = rng.choice((1, 7, 7, 3))
    surf = rng.choice((31, 32, 32, 0))
    tc.write_u8(GP + 0xA82 + 8 * SURF_IDX, surf)
    s = tc.alloc(320, align=16)
    tc.write_u8(s + 311, SURF_IDX)
    r = tc.alloc(2576, align=16)
    tc.write_u32(r + 2568, s)
    sub = tc.alloc(80, align=16)
    for k in range(3):
        tc.write_f32(sub + 0x40 + 4 * k, rng.uniform(0.3, 2.5))
    o = tc.alloc(256, align=16)
    a = rng.uniform(-math.pi, math.pi)
    c, sn = math.cos(a), math.sin(a)
    for i, row in enumerate(((c, 0.0, -sn, 0.0), (0.0, 1.0, 0.0, 0.0), (sn, 0.0, c, 0.0))):
        for k, v in enumerate(row):
            tc.write_f32(o + 0x10 + 16 * i + 4 * k, v)
    vp = _vec(tc, veh + 0x40)
    reach = rng.choice((0.5, 1.5, 3.0, 8.0))
    for k in range(3):
        tc.write_f32(o + 0x50 + 4 * k, vp[k] + rng.uniform(-reach, reach))
    tc.write_f32(o + 0x5C, vp[3])
    tc.write_u32(o + 0x80, sub)
    tc.write_u32(o + 168, r)
    tc.write_u8(o + 198, kind)
    tc.write_u32(veh + 240, o)


class TestChaseCamera0015ADB0(OracleTestCase):
    def _case(self, rng: random.Random, sample: str) -> TestCase:
        tc = TestCase.from_sample(FN, sample, ensure_vu0=True)
        obj = _a0(tc)
        owner = tc.read_u32(obj)
        idx = tc.read_s32(obj + 0x40)
        A, B, C = (tc.read_u32(GP + 0x5B4 + idx * 20 + 4 * k) for k in range(3))

        tc.write_u16(obj + 0xC6, rng.choice((0, 1, 2, 3)))
        tc.write_u16(obj + 0xC4, rng.choice((0, 1, 2, 2)))   # row 3 is B's position: a 200-unit ray off the grid
        tc.write_f32(obj + 0xC8, rng.choice((1.0, 0.2, 0.8, 0.97)))
        flags = tc.read_u32(A + 28)
        tc.write_u32(A + 28, flags | 0x04000000 if rng.random() < 0.5 else flags & ~0x04000000)
        if rng.random() < 0.4:
            sh = tc.read_u32(A + 12)
            tc.write_f32(sh + 96, rng.uniform(-0.4, 0.4))
            tc.write_f32(sh + 104, rng.uniform(-0.4, 0.4))
        cs = rng.choice((1.0, 1.0, 0.2, 0.05))
        for k in range(3):
            tc.write_f32(C + 4 * k, tc.read_f32(C + 4 * k) * cs)

        # camera distance from the target position (B+48)
        bp = _vec(tc, B + 48)
        row = tc.read_u32(obj + 0xC4) & 0xFFFF
        ox_ = tc.read_f32(obj + 0xB0)
        tip = [bp[k] + tc.read_f32(B + 16 * row + 4 * k) * ox_ for k in range(3)]
        cross = (bp[0], bp[2], tip[0], tip[2]) if rng.random() < 0.5 else None
        _terrain(tc, rng, bp[0] - 16.0, bp[2] - 16.0, rng.choice((0, 20, 80)), grid=32, cross=cross)
        d = rng.choice((0.3, 0.8, 2.0, 3.5, 6.0, 12.0))
        th, ph = rng.uniform(-math.pi, math.pi), rng.uniform(-0.6, 0.6)
        dirv = (math.cos(ph) * math.cos(th), math.sin(ph), math.cos(ph) * math.sin(th))
        for k in range(3):
            tc.write_f32(owner + 0x2F0 + 4 * k, bp[k] + d * dirv[k])
        for k in range(3):
            tc.write_f32(obj + 0x90 + 4 * k, rng.uniform(-3, 3))

        veh = tc.read_u32(owner + 0x5D4)
        if veh and rng.random() < 0.7:
            _obstacle(tc, rng, veh)
        tc.set_fargs(rng.choice((1 / 60, 1 / 30, 0.1)))
        return tc

    def test_variants(self):
        rng = random.Random(0x15ADB0)
        samples = [sp.name for sp in list_samples(FN)]
        for i in range(120):
            sample = samples[i % len(samples)]
            with self.subTest(i=i, sample=sample):
                tc = self._case(rng, sample)
                self.assertOracleMatch(FN, tc, label=f"{i}:{sample}", ret_kind="void")


if __name__ == "__main__":
    unittest.main()
