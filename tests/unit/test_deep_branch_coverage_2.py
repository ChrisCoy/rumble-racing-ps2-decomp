"""Second deterministic branch-coverage replay suite (data/branch_vectors_2.json).

Each vector is a recorded sample plus a list of input changes (memory words the function reads, argument registers) that makes
the ORIGINAL execute at least one instruction that no other test reaches. The C is compared with the original bit for bit
through assertMutatedFastMatch. The vectors come from a coverage-guided mutation search that starts from everything the rest
of the suite covers; link-time constants (jump tables, math tables) are never changed, and inputs on which the original and
the C differ are not stored here: they are reported as mismatches.
"""
from __future__ import annotations

import json
import pathlib
import unittest

from tests.oracle import OracleTestCase

DATA = pathlib.Path(__file__).resolve().parent / "data" / "branch_vectors_2.json"
BANDS = ((0x00100000, 0x00120000), (0x00120000, 0x00140000), (0x00140000, 0x00160000), (0x00160000, 0x00180000),
         (0x00180000, 0x00190000), (0x00190000, 0x001A0000), (0x001A0000, 0x001C0000), (0x001C0000, 0x001E0000))


class TestDeepBranchCoverage2(OracleTestCase):
    _data: dict | None = None

    def _run(self, band: int) -> None:
        cls = type(self)
        if cls._data is None:
            cls._data = json.loads(DATA.read_text())
        lo, hi = BANDS[band]
        addrs = [a for a in sorted(cls._data) if lo <= int(a, 16) < hi]
        self.assertTrue(addrs, f"no vectors in {lo:08X}..{hi:08X}")
        for addr in addrs:
            for i, vec in enumerate(cls._data[addr]):
                with self.subTest(fn=addr, vec=i):
                    self.assertMutatedFastMatch(addr, vec["sample"], vec["muts"], label=f"{vec['sample'][:-5]}_v{i:02d}",
                                                max_insns=1_000_000)


def _make(band: int):
    lo, hi = BANDS[band]

    def test(self):
        self._run(band)
    test.__doc__ = f"Replay the harvested branch vectors of {lo:08X}..{hi:08X}."
    return test


for _b in range(len(BANDS)):
    setattr(TestDeepBranchCoverage2, f"test_band_{_b}", _make(_b))

if __name__ == "__main__":
    unittest.main()
