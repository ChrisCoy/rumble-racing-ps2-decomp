"""Oracle tests for 00163400 (oriented box vs terrain wall polygons -> up to 8 contacts).

The recorded samples never reach the contact output (VU0 0x3B8 hit -> 0xA00) nor the per-polygon height modes,
and their terrain is a tiny 10x10 test layout. These cases build a synthetic terrain instead:

  *(gp+0x7CC) -> P, *(P+12) -> world:
    +16 u16 width, +18 u16 height, +32 f32 minX, +40 f32 minZ, +64 vertices (16 B), +76 polygons (8 B),
    +80 cell pointers [width*height]; cell = u8 skip, u8 n, u16 skip[skip], u16 poly_ids[n]
  polygon = u16 v0, u16 v1, u8 ?, u8 ?, u8 height(+4), u8 ?, u8 mode(+6: bits 0-1 low, 2-3 high), u8 flags(+7)

Walls are random segments registered in every cell their bounding box touches. Box sizes range from a single
contact up to boxes covering most of the grid (64-polygon queue cap, 8-contact early return).
"""
from __future__ import annotations

import math
import random
import struct
import unittest

from tests.oracle import OracleTestCase, TestCase

GP = 0x001F16F0
FN = "00163400"
GRID = 16


def _terrain(tc: TestCase, rng: random.Random, n_walls: int) -> None:
    verts, walls = [], []
    for _ in range(n_walls):
        x0, z0 = rng.uniform(1, GRID - 1), rng.uniform(1, GRID - 1)
        a, ln = rng.uniform(0, 2 * math.pi), rng.uniform(0.5, 4.0)
        x1 = min(max(x0 + ln * math.cos(a), 0.1), GRID - 0.1)
        z1 = min(max(z0 + ln * math.sin(a), 0.1), GRID - 0.1)
        y0, y1 = rng.uniform(-1, 1), rng.uniform(-1, 1)
        verts += [(x0, y0, z0, 1.0), (x1, y1, z1, 1.0)]
        walls.append((len(verts) - 2, len(verts) - 1, rng.randrange(256),
                      rng.choice((0, 1, 2, 3)) | rng.choice((0, 4, 8, 12))))
    vbuf = tc.alloc_bytes(b"".join(struct.pack("<4f", *v) for v in verts))
    pbuf = tc.alloc_bytes(b"".join(struct.pack("<HHBBBBBB", i0, i1, 0, 0, h, 0, m, 0) for i0, i1, h, m in walls))
    cells: dict[int, list[int]] = {}
    for k, (i0, i1, _, _) in enumerate(walls):
        (xa, _, za, _), (xb, _, zb, _) = verts[i0], verts[i1]
        for gz in range(int(min(za, zb)), int(max(za, zb)) + 1):
            for gx in range(int(min(xa, xb)), int(max(xa, xb)) + 1):
                cells.setdefault(gz * GRID + gx, []).append(k)
    world = tc.alloc(80 + 4 * GRID * GRID, align=16)
    tc.write_u16(world + 16, GRID)
    tc.write_u16(world + 18, GRID)
    tc.write_f32(world + 32, 0.0)
    tc.write_f32(world + 40, 0.0)
    tc.write_u32(world + 64, vbuf)
    tc.write_u32(world + 76, pbuf)
    for ci, ids in cells.items():
        skip = rng.randrange(3)
        blob = struct.pack("<BB", skip, len(ids)) + b"\0\0" * skip + struct.pack(f"<{len(ids)}H", *ids)
        tc.write_u32(world + 80 + 4 * ci, tc.alloc_bytes(blob, align=4))
    holder = tc.alloc(16, align=16)
    tc.write_u32(holder + 12, world)
    tc.write_u32(GP + 0x7CC, holder)


class TestBoxTerrainContacts00163400(OracleTestCase):
    def _case(self, rng: random.Random, *, n_walls: int, size: float) -> TestCase:
        tc = TestCase.synthetic(load_vu0=True)
        _terrain(tc, rng, n_walls)
        reach = size * 1.6 + 0.6
        # a0 = box matrix (rows 0-2 rotation, row 3 world position); a1 = local centre offset (w = 1)
        pos = (rng.uniform(reach, GRID - reach), rng.uniform(-1.0, 1.5), rng.uniform(reach, GRID - reach))
        centre = (rng.uniform(-0.2, 0.2), rng.uniform(-0.2, 0.2), rng.uniform(-0.2, 0.2), 1.0)
        a = rng.uniform(-math.pi, math.pi)
        c, s = math.cos(a), math.sin(a)
        rows = ((c, 0.0, -s, 0.0), (0.0, 1.0, 0.0, 0.0), (s, 0.0, c, 0.0), (pos[0], pos[1], pos[2], 1.0))
        m = tc.alloc_bytes(b"".join(struct.pack("<4f", *r) for r in rows))
        cen = tc.alloc_bytes(struct.pack("<4f", *centre))
        half = tc.alloc_bytes(struct.pack("<4f", size * rng.uniform(0.6, 1.0), size * rng.uniform(0.3, 1.0),
                                          size * rng.uniform(0.6, 1.0), 0.0))
        out = tc.alloc(64 * 8 + 16, align=16, guard=16)
        tc.set_args(m, cen, half, out)
        return tc

    def test_contacts(self):
        rng = random.Random(0x163400)
        plans = [(12, 1.0)] * 40 + [(40, 2.0)] * 30 + [(120, 4.5)] * 15 + [(200, 7.0)] * 6
        for i, (n_walls, size) in enumerate(plans):
            with self.subTest(i=i, walls=n_walls, size=size):
                tc = self._case(rng, n_walls=n_walls, size=size)
                self.assertOracleMatch(FN, tc, label=f"{i}:{n_walls}:{size}", ret_kind="int")


if __name__ == "__main__":
    unittest.main()
