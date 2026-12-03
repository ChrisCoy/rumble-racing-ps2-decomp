"""Oracle tests for 001168E8 (_dtoa_r) with a populated Bigint free list, so every path runs without the missing heap.

VECTORS hold the hand-picked cases; the sweep covers values x modes 0..5 x digit counts (including <= 0: the "%.0f" and
left-of-the-point roundings) and compares the string, decpt, sign, rve and every heap block. Left out: mode 5 with 0 < |v| < 1 and
ndigits + k < 0, where the ORIGINAL never returns (pow5mult gets the negative exponent b5 - m5), except when the quick path
answers first (0.95 and 0.7 with 0 digits, in VECTORS).
"""
from __future__ import annotations

import math
import random
import struct
import unittest

from tests.oracle import OracleTestCase, TestCase

FN = "001168E8"
VECTORS = [
    (0x3FEE666666666666, 5, 0), (0x3FE6666666666666, 5, 0), (0x4023000000000000, 2, 1), (0x3FD3333333333333, 3, 0),
    (0x3FD3333333333333, 5, 17),
    # quick path fails after the estimate of k was lowered (k must be restored)
    (0x45F3E8FE1569C862, 4, 12), (0x451FD22A8C03A86D, 4, 11), (0x45F418078901D89D, 4, 2), (0x3F843419E30014F9, 2, 3),
    # exactly half of the last kept power of ten, digits left of the point
    (0x4049000000000000, 3, -2), (0x407F400000000000, 3, -3), (0x4014000000000000, 3, -1), (0x40B3880000000000, 3, -4),
    (0x44DFE185CA57C517, 4, 3), (0x400921FB54442D18, 5, 5), (0x1, 4, 10), (0x3FA999999999999A, 5, 2),
    (0x4330000000000000, 2, 5), (0x3FF0000000000000, 4, 17), (0x3FD3333333333333, 2, 5), (0x4023EB851EB851EC, 4, 2),
    (0x0010000000000000, 1, 0), (0x7FF8000000000000, 5, 1), (0x3FE6666666666666, 3, 10), (0x0010000000000000, 4, 5),
    (0xFFF0000000000000, 4, 1), (0x7FEFFFFFFFFFFFFF, 4, 3), (0x4004000000000000, 2, 1), (0x3FA999999999999A, 1, 0),
    (0x3F50624DD2F1A9FC, 0, 0), (0x3FE00014F8B588E3, 3, 10), (0xC01D000000000000, 1, 0), (0x3FE00014F8B588E3, 2, 17),
    (0x3B90000000000000, 2, 17), (0x4202A05F20000000, 3, 17), (0x3FF8000000000000, 2, 1), (0x3FD3333333333333, 1, 0),
    # integers exactly halfway between two digits: round half to even
    (0x4046800000000000, 4, 1), (0x40C09A0000000000, 2, 1), (0x4039000000000000, 2, 1),
    # ties, denormals and all-nines values (rounding rules)
    (0x40F86A0000000000, 4, 2), (0x421F1BC0C1B321F9, 2, 1), (0x4114A6560BF71F0A, 4, 3), (0x3FD0000000000000, 2, 2),
    (0x4303E5E2B34297C5, 4, 2), (0x3E3E7158ACCF111F, 0, 0), (0x403C000000000000, 4, 2), (0x408F3C0000000000, 4, 5),
    (0x3FD8000000000000, 5, 3), (0x40938A0000000000, 2, 1), (0x3F80942ADED4A0CA, 4, 3), (0x3FECCBFB15B573EB, 1, 0),
    (0x3F8C7F174D66B300, 2, 3), (0x3FE5555555555555, 2, 4), (0x4341C37937E08001, 4, 4), (0xC1069CD, 2, 8),
    (0x421F1BC0C1B321F9, 3, 3), (0x3FEFD70A3D70A3D7, 4, 4), (0x4021BECA9EC11185, 2, 1), (0x4023E66666666666, 3, 3),
    (0x4330000000000000, 4, 2), (0x3FE5555555555555, 4, 5), (0x3FD5555555555555, 2, 1), (0x3FB999999999999A, 0, 0),
    (0x3FE0000000000000, 5, 1), (0x3FEFD70A3D70A3D7, 4, 5), (0x3FE0000000000000, 5, 5), (0x429709D6F67EA510, 2, 5),
    (0x3F65D9CEF4DA3F00, 2, 8), (0x4032E66666666666, 5, 5), (0x3E429BF961F9B10F, 2, 5), (0x3FD5555555555555, 5, 8),
    (0x4043D3BFCDC1E522, 3, 8), (0x4021000000000000, 2, 5), (0x4303E5E2B34297C5, 2, 5), (0x3FD3330941C8216C, 4, 4),
    (0x40F1B7AA29E0C721, 3, 3), (0x3F8C7F174D66B300, 2, 5), (0x433F9AA5A80B628A, 4, 4), (0x42F5CF0EECA4DA83, 4, 3),
    (0x1, 5, 2), (0x3FECCBFB15B573EB, 2, 4), (0x433F9AA5A80B628A, 2, 8), (0x40F1B7AA29E0C721, 2, 3),
    (0x3FF8000000000000, 5, 2), (0x3FB6C8B439581062, 5, 2), (0x11FA182C40C60D, 2, 8), (0x3E779B01AC5C200E, 0, 0),
    (0xC1069CD, 4, 5), (0xC1069CD, 5, 2), (0x3EC3F745EBBB085C, 4, 1), (0x3EC3F745EBBB085C, 2, 1),
    (0x3EAE245220634FF3, 2, 2), (0xC1069CD, 1, 0), (0x3FB6C8B439581062, 4, 5), (0x3FEFD70A3D70A3D7, 2, 4),
    (0x4032E66666666666, 5, 1), (0x4058E00000000000, 5, 2), (0x12688B70E62B, 2, 1), (0x405F600000000000, 2, 1),
]


def make_case(value_bits: int, mode: int, ndigits: int) -> TestCase:
    """struct _reent with a free list of Bigints for k = 0..9; value in $a1, results through decpt / sign / rve."""
    tc = TestCase.synthetic()
    reent = tc.alloc(0x200, align=16, guard=16)
    freelist = tc.alloc(16 * 4, align=16, guard=16)
    tc.write_u32(reent + 0x4C, freelist)
    for k in range(10):
        prev = 0
        for _ in range(16 if k < 6 else 4):
            b = tc.alloc(20 + 4 * (1 << k), align=8)
            tc.write_u32(b, prev)
            tc.write_u32(b + 4, k)
            tc.write_u32(b + 8, 1 << k)
            prev = b
        tc.write_u32(freelist + 4 * k, prev)
    decpt, sign, rve = (tc.alloc(16, align=16, guard=16, fill=0x77) for _ in range(3))
    tc.set_args(reent)
    tc.set_reg64(5, value_bits)
    tc.set_reg(6, mode)
    tc.set_reg(7, ndigits)
    tc.set_reg(8, decpt)
    tc.set_reg(9, sign)
    tc.set_reg(10, rve)
    return tc


class TestDtoa001168E8(OracleTestCase):
    def test_vectors(self):
        for value, mode, nd in VECTORS:
            with self.subTest(value=hex(value), mode=mode, ndigits=nd):
                self.assertOracleMatch(FN, make_case(value, mode, nd), label=f"{value:X}/{mode}/{nd}", max_insns=3_000_000)

    def test_sweep(self):
        rng = random.Random(0x1168E8)
        vals = [0.3, 0.5, 0.95, 1.5, 2.5, 9.5, 9.96, 99.99, 0.05, 0.50001, 1e10, 1e22, 1e23, 1e-5, 5e-324, 2.5e-308, 1e15, 0.1,
                0.7, -7.25, 59.94, 1234567890123456789.0, 9007199254740993.0, 0.3146575865605324, -2.5983853818656714e29]
        vals += [rng.uniform(0, 1) * 10.0 ** rng.randrange(-8, 18) for _ in range(12)]
        for v in vals:
            bits = struct.unpack("<Q", struct.pack("<d", v))[0]
            for mode in (0, 1, 2, 3, 4, 5):
                for nd in ((0,) if mode < 2 else (-3, -1, 0, 1, 2, 6, 17)):
                    if mode == 5 and abs(v) < 1 and nd + math.floor(math.log10(abs(v))) < 0:
                        continue
                    with self.subTest(value=v, mode=mode, ndigits=nd):
                        self.assertOracleMatch(FN, make_case(bits, mode, nd), label=f"{v!r}/{mode}/{nd}", max_insns=3_000_000)


if __name__ == "__main__":
    unittest.main()
