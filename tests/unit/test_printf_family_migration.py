"""Synthetic oracle tests for the printf family migrated from naked asm (none of them has recorded samples).

- 0010AFA0 (formatter engine: %c %d %u %x %o %s %e/%f, h/l modifiers, 0-padded width, unknown conversions)
- 0010B568 (kprintf varargs wrapper), 0010B5A0 (scePrintf: swaps the output callback), 0011A888 (_printf_r):
  the variadic registers are spilled as 64-bit slots at the original frame offsets and handed to the callee.
- 0011D738 (__moddi3): signs, 32/64-bit divisors, normalisation shifts, random operands.

The output callback D_001DBF70 is pointed at a stub that logs every character, so the printed text is part of
the compared memory.
"""
from __future__ import annotations

import random
import struct
import unittest

from tests.oracle import OracleTestCase, TestCase

CB = 0x001DBF70          # output callback pointer used by 0010AFA0
M64 = (1 << 64) - 1


def cb_recorder(tc):
    """callback stub: log[(*cnt)++] = a0"""
    cnt = tc.alloc(16)
    log = tc.alloc(0x200)
    code = [0x3C080000 | (cnt >> 16), 0x35080000 | (cnt & 0xFFFF), 0x8D090000,
            0x3C0A0000 | (log >> 16), 0x354A0000 | (log & 0xFFFF), 0x01495021,
            0xA1440000, 0x25290001, 0x03E00008, 0xAD090000]
    stub = tc.alloc(len(code) * 4)
    for i, w in enumerate(code):
        tc.write_u32(stub + i * 4, w)
    return stub


def f32bits(x):
    return struct.unpack("<I", struct.pack("<f", x))[0]


FMT_CASES = [
    (b"%d %d %d %d", [0, 7, -1, -2147483648]),
    (b"%ld %ld", [-(1 << 40), (1 << 62) + 5]),
    (b"%hd|%hu|%hx|%ho", [0xFFFF8001, 0x1FFFF, 0xABCDEF, 0x7777777]),
    (b"%u %u %lu", [0, 4000000000, M64]),
    (b"%x %X %lx %o %lo", [0, 0xDEADBEEF, 0x123456789ABCDEF0, 8, 0o1234567012345]),
    (b"%05d|%012x|%40u|%3o|%0d", [42, 0xABC, 7, 0o777, 5]),
    (b"%08d|%02x", [123456789, 0x12345]),
    (b"%c%c%c", [ord("A"), 0x1FF, 0x80]),
    (b"%s|%s|%s", ["hello", "", "x"]),
    (b"%f %e %f", [f32bits(0.0), f32bits(1.5), f32bits(-3.25)]),
    (b"%% %q %z %", [1]),
    (b"no args at all\t!", []),
    (b"%l%h%d", [99]),
]

WRAP_CASES = [
    (b"%d|%x|%s|%c|%u", [-1234, 0xBEEF, "str", ord("Q"), 4000000000]),
    (b"%5d%-4x%08X%%", [42, 0xA, 0x1234ABCD]),
    (b"a=%d b=%d c=%d d=%d e=%d f=%d", [1, -2, 3, -4, 5, -6]),
    (b"plain", []),
]


def _arg(tc, v):
    if isinstance(v, str):
        return tc.alloc_cstr(v.encode())
    return v & M64 if v >= 0 else (v & M64)


def _sext32(v):
    return ((v ^ 0x80000000) - 0x80000000) & M64 if v < (1 << 32) else v


class TestPrintfFamilyMigration(OracleTestCase):
    def test_0010AFA0_formatter(self):
        for fmt, vals in FMT_CASES:
            tc = TestCase.synthetic(load_vu0=False)
            tc.write_u32(CB, cb_recorder(tc))
            f = tc.alloc_cstr(fmt)
            ap = tc.alloc(8 * max(1, len(vals)) + 16, align=16)
            for i, v in enumerate(vals):
                v = _arg(tc, v)
                tc.write_u32(ap + 8 * i, v & 0xFFFFFFFF)
                tc.write_u32(ap + 8 * i + 4, (v >> 32) & 0xFFFFFFFF)
            tc.set_args(f, ap)
            with self.subTest(fmt=fmt):
                self.assertOracleMatch("0010AFA0", tc, label=fmt.decode())

    def _wrapper(self, fn):
        for fmt, vals in WRAP_CASES:
            tc = TestCase.synthetic(load_vu0=False)
            tc.write_u32(CB, cb_recorder(tc))
            f = tc.alloc_cstr(fmt)
            a = [_sext32(_arg(tc, v)) for v in vals]
            if fn == "0011A888":
                reent = tc.alloc(0x100)
                tc.write_u32(reent + 8, tc.alloc(0x100))
                tc.set_args64(reent, f, *a)
            else:
                tc.set_args64(f, *a)
            with self.subTest(fmt=fmt):
                self.assertOracleMatch(fn, tc, label=fmt.decode(), ret_kind=None if fn == "0010B5A0" else "int")

    def test_0010B568_kprintf(self):
        self._wrapper("0010B568")

    def test_0010B5A0_scePrintf(self):
        self._wrapper("0010B5A0")

    def test_0011A888_printf_r(self):
        self._wrapper("0011A888")

    def test_0011D738_moddi3(self):
        pairs = [(7, 3), (-7, 3), (7, -3), (-7, -3), (0, 5), (123456789, 10), (-1, 10), (1 << 40, 10),
                 (-(1 << 40) - 17, 10), ((1 << 63) - 1, 10), (-(1 << 63), 10), ((1 << 63) - 1, (1 << 33) + 1),
                 (0x123456789ABCDEF, 0xFEDCBA987), (0x7FFFFFFF00000000, 0x80000000), (5, 1 << 40),
                 (-(1 << 62), -(1 << 35) - 3), (0xFFFFFFFF, 0x10000), (0x100000000, 0xFFFF), (99, 0x1000000),
                 (1 << 50, 0x1234), (0xFFFFFFFFFFFF, 0x10001), (-(1 << 63), -1)]
        rnd = random.Random(7)
        for _ in range(40):
            a = rnd.getrandbits(rnd.choice((8, 31, 32, 33, 48, 63))) * rnd.choice((1, -1))
            b = rnd.getrandbits(rnd.choice((4, 16, 24, 32, 33, 40, 62))) or 3
            pairs.append((a, b * rnd.choice((1, -1))))
        for a, b in pairs:
            tc = TestCase.synthetic(load_vu0=False)
            tc.set_args64(a & M64, b & M64)
            with self.subTest(a=a, b=b):
                self.assertOracleMatch("0011D738", tc, label=f"{a}%{b}", ret_kind="int64")


if __name__ == "__main__":
    unittest.main()
