"""Oracle tests for 00132970 (object billboard list: material batches through the strip renderer, particles).

The recorded samples of 00132970 all take an early return (object hidden / nothing to draw), so the body never
ran. These cases use the 001718F0 sample memory instead, which holds a live renderer state (render state at
gp-0x7B50, camera block at gp+0x3B0, strip renderer at gp-0x3DA0 with its vtables at 0x1ED920 / 0x1ED930,
texture table at gp-0x7B10 and the particle list at gp+0x33A0), and build a synthetic object:

  ctx +0x0C flags: 0x20000 has-matrix, 0x40000 add-parent-translation, 0x80000 multiply-by-parent
      +0x10 inline material, +0x120 local matrix, +0x160 parent matrix (or NULL)
      +0x170 first item, +0x174 item count, +0x178 items to visit (> count wraps around), +0x184 items
  item (128 B): +0 position, +0x20..+0x2C colour floats, +0x30 material (-1 inline, 0..5 table), +0x34 flags
      (0x2A + sprite visibility check, 0x04000000 hidden), +0x50 size, +0x54 sprite (+10 index into a1 table),
      +0x60 angle
  material (0x1E0420 + id * 128): +0 texture id (-1 none), +4 flags (0x200 additive, 0x80 / 0x1000 alpha modes,
      0x8000 / 0x20000 / 0x10000 / 0x100000 / 0x80000 / 0x40000 particle kinds)
Runs of equal materials form batches; hidden items, material changes and the wrap close a batch. The particle
list is sometimes pre-filled close to its 160-entry cap. Also varied: the render-state dirty bytes (+0x40 / +0x90),
the texture flag byte +71 (CLAMP bits) of textures 0-3, and a NULL camera block (identity view matrix).
Not reachable: the identity fallback for cam+0x80 (pointer + offset is never NULL).
"""
from __future__ import annotations

import math
import random
import struct
import unittest

from tests.oracle import OracleTestCase, TestCase

GP = 0x001F16F0
FN = "00132970"
MAT_TABLE = 0x001E0420
EMIT_FLAGS = (0x8000, 0x20000, 0x10000, 0x100000, 0x80000, 0x40000)


def _mat4(tc: TestCase, rng: random.Random) -> int:
    a = rng.uniform(-math.pi, math.pi)
    c, s = math.cos(a), math.sin(a)
    rows = ((c, 0.0, -s, 0.0), (0.0, 1.0, 0.0, 0.0), (s, 0.0, c, 0.0),
            (rng.uniform(-20, 20), rng.uniform(-5, 5), rng.uniform(-20, 20), 1.0))
    return tc.alloc_bytes(b"".join(struct.pack("<4f", *r) for r in rows))


def _material(rng: random.Random) -> tuple[int, int]:
    tex = rng.choice((-1, 0, 1, 2, 3))
    flags = rng.choice((0, 0, 0x200, 0x80, 0x1000, 0x200 | 0x80))
    if rng.random() < 0.4:
        flags |= rng.choice(EMIT_FLAGS)
        if rng.random() < 0.3:
            flags |= rng.choice(EMIT_FLAGS)
    return tex, flags


class TestSpriteBatches00132970(OracleTestCase):
    def _case(self, rng: random.Random) -> TestCase:
        tc = TestCase.from_sample("001718F0", "s000.json", ensure_vu0=True)
        for m in range(6):
            tex, flags = _material(rng)
            tc.write_s32(MAT_TABLE + m * 128, tex)
            tc.write_u32(MAT_TABLE + m * 128 + 4, flags)
            tc.write_f32(MAT_TABLE + m * 128 + 16, rng.uniform(0, 5))
            tc.write_f32(MAT_TABLE + m * 128 + 20, rng.choice((0.0, 1.0)))

        rs = tc.read_u32(GP - 0x7B50)
        for off in (0x40, 0x90):
            tc.write_u8(rs + off, rng.choice((0, 1, 1, 2)))
        for t in range(4):
            tc.write_u8(tc.read_u32(GP - 0x7B10 + 64 * t) + 71, rng.randrange(4))
        if rng.random() < 0.1:
            tc.write_u32(GP + 0x3B0, 0)

        ctx = tc.alloc(0x200, align=16)
        flags = rng.choice((0, 0x20000, 0x20000 | 0x40000, 0x20000 | 0x80000, 0x20000 | 0xC0000))
        if rng.random() < 0.1:
            flags |= rng.choice((0x01000000, 0x8000))
        tc.write_u32(ctx + 12, flags)
        tex, mflags = _material(rng)
        tc.write_s32(ctx + 16, tex)
        tc.write_u32(ctx + 20, mflags)
        local = _mat4(tc, rng)
        tc.write_bytes(ctx + 0x120, bytes(tc.read_u8(local + i) for i in range(64)))
        tc.write_u32(ctx + 0x160, _mat4(tc, rng) if rng.random() < 0.7 else 0)

        n = rng.randrange(1, 14)
        items = tc.alloc(128 * n, align=16)
        vis = tc.alloc(8 * 8 + 16, align=16)
        for k in range(8):
            tc.write_u8(vis + 8 * k + 8, rng.choice((0, 2)))
        run_mat = rng.choice((-1, 0, 1, 2))
        for i in range(n):
            it = items + 128 * i
            for k in range(3):
                tc.write_f32(it + 4 * k, rng.uniform(-10, 10))
            tc.write_f32(it + 12, 1.0)
            for k in range(4):
                tc.write_f32(it + 32 + 4 * k, rng.uniform(0, 255))
            if rng.random() < 0.35:
                run_mat = rng.choice((-1, 0, 1, 2, 3, 4, 5))
            tc.write_s32(it + 48, run_mat)
            iflags = 0
            if rng.random() < 0.15:
                iflags |= 0x04000000
            if rng.random() < 0.3:
                iflags |= rng.choice((0x2, 0x8, 0x20))
                if rng.random() < 0.7:
                    spr = tc.alloc(16, align=4)
                    tc.write_u8(spr + 10, rng.randrange(8))
                    tc.write_u32(it + 84, spr)
            tc.write_u32(it + 52, iflags)
            tc.write_f32(it + 80, rng.uniform(0.2, 6.0))
            tc.write_f32(it + 96, rng.uniform(-3.0, 3.0))
        first = rng.randrange(n)
        tc.write_s32(ctx + 0x170, first)
        tc.write_s32(ctx + 0x174, n)
        tc.write_s32(ctx + 0x178, rng.choice((n - first, n, n + 3, 0)))
        tc.write_u32(ctx + 0x184, items)

        ps = tc.read_u32(GP + 0x33A0)
        tc.write_s32(ps + 0x1E00, rng.choice((0, 0, 100, 157, 159, 160)))
        tc.set_args(ctx, vis)
        return tc

    def test_variants(self):
        rng = random.Random(0x132970)
        for i in range(150):
            with self.subTest(i=i):
                tc = self._case(rng)
                self.assertOracleMatch(FN, tc, label=str(i), ret_kind="void")


if __name__ == "__main__":
    unittest.main()
