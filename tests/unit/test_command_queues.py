"""Oracle tests for the three 4-entry command queues at object+0xB8 (0016BE90, 0017BD40, 001BD470).

The removal helpers (0016BE50 / 0016C9F0) shift the remaining commands down, so after a handled command the loop must look at
the SAME slot again; only an unknown command advances. Every ordered pair of commands is checked, plus random full queues.
"""
from __future__ import annotations

import random
import unittest

from tests.oracle import GP_BASE, OracleTestCase, TestCase

QUEUE = 0xB8


def _object(rng: random.Random, queue) -> tuple[TestCase, int]:
    tc = TestCase.synthetic()
    obj = tc.alloc_bytes(bytes(rng.randrange(256) for _ in range(0x200)), align=16, guard=16)
    tc.write_bytes(obj + QUEUE, bytes(8))
    for i, (cmd, val) in enumerate(queue):
        tc.write_bytes(obj + QUEUE + 2 * i, bytes([cmd, val]))
    return tc, obj


def _queues(rng: random.Random, cmds, vals, n_full: int):
    for a in cmds:
        yield [(a, rng.choice(vals))]
        for b in cmds:
            yield [(a, rng.choice(vals)), (b, rng.choice(vals))]
    for _ in range(n_full):
        yield [(rng.choice(cmds), rng.choice(vals)) for _ in range(rng.choice((3, 4)))]


class TestCommandQueues(OracleTestCase):
    def test_001BD470(self):
        rng = random.Random(0x1BD470)
        for q in _queues(rng, (0x78, 0x79, 0x7A, 0x10, 0xFF), (0, 1, 0x7F, 0xFF), 60):
            for script in (0, 1):
                with self.subTest(queue=q, script=script):
                    tc, obj = _object(rng, q)
                    text = tc.alloc(16, align=16, guard=16)      # empty script: 00126AD0 is not entered
                    tc.write_u32(obj + 0xE4, text if script else 0)
                    tc.set_args(obj)
                    self.assertOracleMatch("001BD470", tc, label=str(q), max_insns=100_000)

    def test_0017BD40(self):
        rng = random.Random(0x17BD40)
        for q in _queues(rng, (*range(1, 0x19), 0x80, 0xFF), (0, 1, 5, 0x1F), 150):
            with self.subTest(queue=q):
                tc, obj = _object(rng, q)
                entries = tc.alloc(0x20 * 0x20 + 0x40, align=16, guard=16, fill=0x5A)
                tc.write_u32(obj + 0xF0, entries)
                tc.set_args(obj)
                self.assertOracleMatch("0017BD40", tc, label=str(q), max_insns=100_000)

    def test_0016BE90(self):
        rng = random.Random(0x16BE90)
        # '=' (0x3D) and '<' (0x3C) call back into the engine / the object's callback: '<' is kept to counts that skip it
        cmds = (0x38, 0x39, 0x3A, 0x3B, 0x3F, 0x40, 0x41, 0x42, 0x43, 0x45, 0x64, 0x65, 0x10, 0xFF)
        for q in _queues(rng, cmds, (0, 1, 2, 0x80, 0xFF), 150):
            with self.subTest(queue=q):
                tc, obj = _object(rng, q)
                tc.write_u32(obj + 0xA0, 0)
                tc.write_u32(obj + 0xB0, rng.choice((1, 3)))
                tc.write_u32(obj + 0xD4, rng.getrandbits(32) & ~0x01000000)
                tc.write_u32(GP_BASE + 0xF08, obj)
                self.assertOracleMatch("0016BE90", tc, label=str(q), max_insns=100_000)

    def test_0016BE90_count_command(self):
        """'<' clears the flag and, when the count is <= 0, skips the callback; the next command must still run."""
        rng = random.Random(0x3C)
        for count in (-0x8000, -5, -1):
            for nxt in ((0x3A, 7), (0x3F, 1), (0x39, 3)):
                for val in (0, 1):
                    with self.subTest(count=count, nxt=nxt, val=val):
                        tc, obj = _object(rng, [(0x3C, val), nxt])
                        tc.write_u32(obj + 0xA0, 0)
                        tc.write_u32(obj + 0xB0, 1)
                        tc.write_s16(obj + 0xC4, count)
                        tc.write_u32(obj + 0xD4, 0xFEFFFFFF)
                        tc.write_u32(GP_BASE + 0xF08, obj)
                        self.assertOracleMatch("0016BE90", tc, label=f"{count}/{nxt}", max_insns=100_000)


if __name__ == "__main__":
    unittest.main()
