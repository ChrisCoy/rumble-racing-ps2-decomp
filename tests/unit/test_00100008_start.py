"""Oracle test for 00100008 (_start, C with inline asm for the quadword store, $gp / $sp setup, syscalls, `ei`).

_start never returns (it runs main), so both the original and the C build are run from the same machine state
until they enter main (0x00121620); there the cases compare $gp, $sp, main's arguments $a0 / $a1, the ordered
syscall / I/O event list (SetupThread 60, SetupHeap 61, FlushCache 100 with their arguments) and the BSS range
0x001EEF80..0x0024B020 (cleared, with random garbage planted first). The whole sandbox suite also boots through it.
"""
from __future__ import annotations

import random
import unittest

import tests.oracle as O
from tests.oracle import OracleTestCase, TestCase, list_samples

MAIN = 0x00121620
BSS_LO, BSS_HI = 0x001EEF80, 0x0024B020


class _Stop(Exception):
    pass


class _StopAtMain:
    def add(self, pc):
        if pc == MAIN:
            raise _Stop()


class TestStart00100008(OracleTestCase):
    def _run(self, tc, entry, segs):
        machines = []
        orig_setup = O.dt._setup

        def grab(*a, **k):
            m = orig_setup(*a, **k)
            machines.append(m)
            return m

        O.dt._setup = grab
        try:
            _, mem, _, err = O._run_with_io(tc.st, entry, segs, 2_000_000, tc._io_init, trace=_StopAtMain())
        finally:
            O.dt._setup = orig_setup
        self.assertIn("_Stop", err or "", f"did not reach main: {err}")
        m = machines[-1]
        regs = {r: m.gpr[r] & 0xFFFFFFFF for r in (4, 5, 28, 29)}
        return regs, list(mem.events), mem

    def test_reaches_main_identically(self):
        rng = random.Random(0x100008)
        segs, entry, _ = O.get_compiled_c("00100008")
        src = [sp.name for sp in list_samples("00109620")]
        for i in range(4):
            with self.subTest(i=i):
                tc = TestCase.from_sample("00109620", src[i % len(src)])
                for _ in range(64):
                    tc.write_u32(rng.randrange(BSS_LO, BSS_HI, 4), rng.getrandbits(32))
                tc.write_u32(0x001F5C00, rng.randrange(1, 4))
                ro, eo, mo = self._run(tc, 0x00100008, None)
                rc, ec, mc = self._run(tc, entry, segs)
                self.assertEqual(ro, rc)
                self.assertEqual(eo, ec)
                self.assertGreaterEqual(sum(1 for e in eo if e[0] == "syscall"), 3)
                for a in range(BSS_LO, BSS_HI, 4):
                    ob = bytes(mo.byte_at(a + k) for k in range(4))
                    cb = bytes(mc.byte_at(a + k) for k in range(4))
                    if ob != cb or ob != b"\0\0\0\0":
                        self.fail(f"BSS {a:08X}: orig {ob.hex()} c {cb.hex()}")


if __name__ == "__main__":
    unittest.main()
