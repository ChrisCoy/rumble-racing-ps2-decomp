"""Oracle tests for the functions fixed after the recorded-mismatch review (2026-11-29).

Every case compares the original instructions with the C; each test fails on the C it was written against.
"""
from __future__ import annotations

import random
import unittest

from tests.oracle import GP_BASE, M32, OracleTestCase, TestCase, elf_base_ram, f32_bits, list_samples, run_oracle

FLOAT_ONE = 0x3F800000


def _samples(addr: str) -> list[str]:
    return [s.name for s in list_samples(addr)]


class TestMismatchReviewFixes(OracleTestCase):
    def test_00174980_draft_order(self):
        """Two type-7 racers: the meter only fills when B's byte +0x3D is strictly below A's."""
        for s in _samples("00174980"):
            for ta, tb in ((7, 7), (7, 1), (1, 7), (1, 1)):
                for a3d, b3d in ((0, 0), (1, 2), (2, 1), (2, 2), (0, 255), (255, 0), (127, 128), (128, 127)):
                    with self.subTest(sample=s, types=(ta, tb), a3d=a3d, b3d=b3d):
                        tc = TestCase.from_sample("00174980", s)
                        a, b = tc.st["gpr"][4] & M32, tc.st["gpr"][5] & M32
                        tc.st["fpr"][12] = f32_bits(1.0)
                        tc.write_f32(a + 0xD8, 100.0)
                        for o, v, t in ((a, a3d, ta), (b, b3d, tb)):
                            p = tc.alloc(0x80, align=16, guard=16)
                            tc.write_u8(p + 0x3D, v)
                            tc.write_u32(o + 0x158, p)
                            tc.write_u8(o + 0xC6, t)
                            tc.write_f32(o + 0x11C, 1.0)
                        tc.write_f32(a + 0x118, 2.0)
                        tc.write_f32(b + 0x118, 1.0)
                        for k, v in enumerate((0.0, 0.0, 0.0, 1.0)):
                            tc.write_f32(a + 0x40 + 4 * k, v)
                            tc.write_f32(b + 0x40 + 4 * k, 1.0 if k == 2 else v)
                        self.assertOracleMatch("00174980", tc)

    def test_0015BC70_table_stride(self):
        """The three tables hold 20-byte entries; only the entry of the tested index is filled in."""
        for s in _samples("0015BC70"):
            for idx in range(4):
                with self.subTest(sample=s, index=idx):
                    tc = TestCase.from_sample("0015BC70", s)
                    st = tc.st["gpr"][4] & M32
                    base = GP_BASE + 0x5B4
                    entry = bytes(tc.st["ram"][base + 20 * tc.read_u32(st + 0x40):][:20])
                    self.assertNotEqual(entry[4:8], bytes(4))
                    tc.write_bytes(base, bytes(80))
                    tc.write_bytes(base + 20 * idx, entry)
                    tc.write_u32(st + 0x40, idx)
                    self.assertOracleMatch("0015BC70", tc, must_reach=(0x15BD5C,))

    def test_001870C0_unlock_tables(self):
        """The unlock tables with their link-time contents, for every limit, over three different save states."""
        elf = elf_base_ram()
        for s in _samples("001870C0"):
            for limit in range(-1, 16):
                for fill in (None, 0, 1):
                    with self.subTest(sample=s, limit=limit, fill=fill):
                        tc = TestCase.from_sample("001870C0", s)
                        tc.write_bytes(0x1EBA00, elf[0x1EBA00:0x1EBC80])
                        if fill is not None:
                            tc.write_bytes(0x228640 + 0x102, bytes([fill]) * 0x6C)
                        tc.set_reg(4, limit)
                        self.assertOracleMatch("001870C0", tc)

    def test_0017F500_modes(self):
        """Every mode with the flag clear and set, both sides of the +0x136 limit and of the time limit."""
        elf = elf_base_ram()
        # its own recording lacks the heap that modes 2, 8, 9 and 11 allocate from: use recordings of two callees on the same
        # kind of object, with the data pages they did not touch (jump table, table at 0x1EB7E0) as linked
        for src, s in (("001463D0", "s000.json"), ("0017F0E0", "s000.json"), ("0017F0E0", "s001.json")):
            for mode in range(14):
                for flag in (0, 1):
                    for kind in (1, 7):
                        for b136 in (0, 3, 4, 200):
                            for t in (0, 599, 600, 3000):
                                with self.subTest(sample=src + "/" + s, mode=mode, flag=flag, kind=kind, b136=b136, time=t):
                                    tc = TestCase.from_sample(src, s, ensure_vu0=True)
                                    for pg in range(0x1E0, 0x200):
                                        if pg not in tc.st["present"]:
                                            tc.st["ram"][pg << 12:(pg + 1) << 12] = elf[pg << 12:(pg + 1) << 12]
                                    tc.st["present"] = None
                                    obj = tc.st["gpr"][4] & M32
                                    tc.write_u8(obj + 0x136, b136)
                                    tc.write_u8(obj + 0xC6, kind)
                                    tc.set_reg(5, mode)
                                    tc.set_reg(6, flag)
                                    tc.set_reg(7, t)
                                    self.assertOracleMatch("0017F500", tc, max_insns=2_000_000)

    def test_00166110_single_view(self):
        """One view and D_00228880 == 0: the view selected is 1."""
        n = 0
        for s in _samples("00166110"):
            for v in (0, 1, 2):
                with self.subTest(sample=s, v=v):
                    tc = TestCase.from_sample("00166110", s)
                    if tc.read_u32(GP_BASE + 0x9C8) != 1:
                        continue
                    n += 1
                    tc.write_u8(0x228880, v)
                    self.assertOracleMatch("00166110", tc, max_insns=4_000_000)
        self.assertGreater(n, 0)

    def test_001ACC30_slot_flag(self):
        """Slot byte +0x23 is written with 0 as well as 1 (stale contents must not survive)."""
        for s in _samples("001ACC30"):
            for kind in (0, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0xFF):
                for stale in (0, 1, 0x80):
                    for gate in (0, 1):
                        with self.subTest(sample=s, kind=kind, stale=stale, gate=gate):
                            tc = TestCase.from_sample("001ACC30", s)
                            tc.write_u32(GP_BASE + 6872, gate)
                            buf = 0x2400C0 + tc.read_u32(GP_BASE + 6884) * 0xCC0 + 0xA40
                            for i in range(8):
                                tc.write_u8(GP_BASE + 2690 + 8 * i, kind)
                                tc.write_u8(buf + 64 * i + 0x23, stale)
                            self.assertOracleMatch("001ACC30", tc)

    def test_00172800_w_lane(self):
        """The offset is only rotated (rows 0-2) and its w is copied; jitter on and off."""
        for s in _samples("00172800"):
            for w in (0.0, 1.0, -2.5, 1e6):
                for flags in (0x80000010, 0x80000000, 0x10):
                    for amp in (0.0, 0.75):
                        with self.subTest(sample=s, w=w, flags=hex(flags), amp=amp):
                            tc = TestCase.from_sample("00172800", s)
                            src = tc.st["gpr"][4] & M32
                            m = tc.alloc_mat4([(0.25, 0.5, 0.75, 1.0), (1.25, -1.5, 1.75, 2.0), (2.25, 2.5, -2.75, 3.0), (3.25, 3.5, 3.75, 1.0)])
                            tc.write_u32(src + 0x68, (tc.read_u32(src + 0x68) & 0x7FFFFFEF) | flags)
                            tc.write_u32(src + 0xA0, m)
                            tc.write_f32(src + 0x70, amp)
                            for k, v in enumerate((1.0, 2.0, -3.0, w)):
                                tc.write_f32(src + 0x80 + 4 * k, v)
                            self.assertOracleMatch("00172800", tc)

    def test_00146F50_w_lane(self):
        """The velocity's w is copied, not halved."""
        for s in _samples("00146F50"):
            for ratio in (0.0, -1.0):
                for w in (0.0, 0.0625, 1.0, -8.0):
                    with self.subTest(sample=s, ratio=ratio, w=w):
                        tc = TestCase.from_sample("00146F50", s)
                        ctx = tc.st["gpr"][4] & M32
                        tc.write_f32(tc.read_u32(ctx + 0xC) + 0x6C, w)
                        tc.st["fpr"][12] = f32_bits(ratio)
                        self.assertOracleMatch("00146F50", tc, max_insns=1_000_000, must_reach=(0x146FBC,))

    def test_0019BE70_negative_counter(self):
        """The frame counter is divided as a signed number."""
        for s in _samples("0019BE70"):
            for v in (0, 1, 49, 50, 519, 520, 1000, 0x7FFFFFFF, -1, -7, -49, -50, -51, -521, -1000, -0x80000000):
                with self.subTest(sample=s, counter=v):
                    tc = TestCase.from_sample("0019BE70", s)
                    tc.write_s32(GP_BASE + 0xBD0, v)
                    self.assertOracleMatch("0019BE70", tc, max_insns=1_000_000)

    def test_00123DC0_signed_progress(self):
        for s in _samples("00123DC0"):
            for step in (0, 1, 2, 5, 8, 300, 0x7FFF, -1, -2, -3, -4, -100, -0x8000):
                for flag in (0, 1):
                    for limit in (1, 5, 8, 255):
                        for div in (0, 1, 600, 0xFFFE, 0xFFFF):
                            with self.subTest(sample=s, step=step, flag=flag, limit=limit, div=div):
                                tc = TestCase.from_sample("00123DC0", s)
                                e = GP_BASE - 0x1D10 + 216 * tc.read_u32(GP_BASE - 0x1D14)
                                tc.write_u16(e + 0x16, div)
                                tc.write_s16(e + 0x1A, step)
                                tc.write_u8(GP_BASE + 0xACE, flag)
                                tc.write_u8(GP_BASE + 0xA80, limit)
                                self.assertOracleMatch("00123DC0", tc)

    def test_00177400_signed_place(self):
        """car+0xF0 is a signed byte when the finishing place is stored."""
        n = 0
        for s in _samples("00177400"):
            for place in (0, 1, 7, 0x7F, 0x80, 0xAB, 0xFE, 0xFF):
                with self.subTest(sample=s, place=place):
                    tc = TestCase.from_sample("00177400", s)
                    car = tc.st["gpr"][4] & M32
                    tc.write_u8(car + 0xC6, 1)
                    tc.write_u8(car + 0xF0, place)
                    res = self.assertOracleMatch("00177400", tc)
                    n += 0x1774D8 in res.orig_pcs
        self.assertGreater(n, 0)

    def test_001783B0_unsigned_node(self):
        """The path node number is an unsigned halfword: own lookup table with one target in the selected cell."""
        cells = 0x4100
        found = 0
        for s in _samples("001783B0"):
            for node in (0, 3, 4, 0x7FFC, 0x7FFF, 0x8000, 0x8001, 0x826C, 0xFFFC, 0xFFFF):
                for kind in (8, 2):
                    with self.subTest(sample=s, node=node, kind=kind):
                        tc = TestCase.from_sample("001783B0", s)
                        me = tc.st["gpr"][4] & M32
                        tc.write_u16(tc.read_u32(me + 0xB4) + 8, node)
                        tc.write_s32(GP_BASE + 0xBC8, 3600)
                        tc.write_u8(me + 0x134, 0xFF)
                        table = tc.alloc(4 * cells, align=16, guard=16)
                        obj = tc.alloc(0x180, align=16, guard=16)
                        tc.write_u32(GP_BASE + 3852, cells)
                        tc.write_u32(GP_BASE + 3856, table)
                        tc.write_u32(table + 4 * ((node >> 2) + 1), obj)
                        tc.write_bytes(obj + 0x40, bytes(tc.st["ram"][me + 0x40:me + 0x50]))
                        tc.write_u32(obj + 0xB0, 1)
                        tc.write_u16(obj + 0xC0, 0xFFF0)
                        tc.write_u8(obj + 0xC6, kind)
                        tc.write_u32(obj + 0xD4, 0x10)
                        tc.write_s32(obj + 0xEC, -1)
                        res = self.assertOracleMatch("001783B0", tc)
                        found += 0x178598 in res.orig_pcs or 0x178628 in res.orig_pcs
        self.assertEqual(found, 3 * 10 * 2)

    def test_00158880_side_probes(self):
        """The two side probes run along +-row 0 of the entry's matrix. Own 32 x 32 collision grid with one wall on the +x side and one
        on the -x side of the car (either may be missing); row 0 or row 2 points along x, so the nearer side (flag 0x10) depends on it."""
        n = {0x00: 0, 0x10: 0}
        far = (16.0, 0.0, 16.0)
        for s in _samples("00158880"):
            for rows in (0, 2):
                for sign in (1.0, -1.0):
                    for right in (None, 1.25, 3.0, 4.5):
                        for left in (None, 1.5, 3.0, 4.0):
                            for d8 in (1, 0x11, 0x10):
                                with self.subTest(sample=s, xrow=rows, sign=sign, right=right, left=left, d8=hex(d8)):
                                    tc = TestCase.from_sample("00158880", s, ensure_vu0=True)
                                    tc.st["present"] = None
                                    actor = tc.st["gpr"][4] & M32
                                    sub, idx = tc.read_u32(actor + 0x88), tc.read_u32(actor + 0x40)
                                    tc.write_u32(sub + 4, 0)
                                    tc.write_u32(sub + 0x1A0, 0)
                                    tc.write_u32(actor + 0xD8, d8)
                                    m = [(0.0, 0.0, 1.0, 0.0), (0.0, 1.0, 0.0, 0.0), (0.0, 0.0, 1.0, 0.0), (*far, 1.0)]
                                    m[rows] = (sign, 0.0, 0.0, 0.0)
                                    tc.write_u32(GP_BASE + 0x5B8 + 20 * idx, tc.alloc_mat4(m))
                                    walls = [x for x in (right and 16.0 + right, left and 16.0 - left) if x]
                                    verts = tc.alloc(16 * 16, align=16, guard=16)
                                    edges = tc.alloc(8 * 16, align=16, guard=16)
                                    cell = tc.alloc(0x40, align=16, guard=16)
                                    tc.write_u8(cell + 1, 2 * len(walls))
                                    for i, x in enumerate(walls):
                                        for j in range(2):      # both windings
                                            e = 2 * i + j
                                            tc.write_u16(cell + 2 + 2 * e, e)
                                            for k in range(2):
                                                v = 2 * e + k
                                                z = 1.0 if k == j else 31.0
                                                tc.write_u16(edges + 8 * e + 2 * k, v)
                                                for c, f in enumerate((x, 0.0, z, 1.0)):
                                                    tc.write_f32(verts + 16 * v + 4 * c, f)
                                    grid = tc.alloc(0x50 + 4 * 32 * 33, align=16, guard=16)
                                    tc.write_u16(grid + 0x10, 32)
                                    tc.write_u32(grid + 0x40, verts)
                                    tc.write_u32(grid + 0x4C, edges)
                                    for c in range(32 * 33):
                                        tc.write_u32(grid + 0x50 + 4 * c, cell)
                                    world = tc.alloc(0x40, align=16, guard=16)
                                    tc.write_u32(world + 0xC, grid)
                                    tc.write_u32(GP_BASE + 0x7CC, world)
                                    tc.write_u32(GP_BASE + 0x820, verts)
                                    res = self.assertOracleMatch("00158880", tc, max_insns=1_000_000)
                                    if d8 & 1:
                                        n[0x10 if 0x158C30 in res.orig_pcs else 0] += 1
        self.assertGreater(n[0], 0)
        self.assertGreater(n[0x10], 0)

    def test_0016A4B0_scale_rounding(self):
        """Scaled light matrix: both passes scale whole rows, so the products round as (view * scale[c]) * scale[r]."""
        views = [((0.8164966, 0.5773503, 0.1234567, 0.0), (-0.4082483, 0.7071068, 0.3333333, 0.0), (0.2672612, -0.1111111, 0.9365858, 0.0)),
                 ((0.0712345, -0.9876543, 0.1414214, 0.0), (0.6180340, 0.2718282, -0.7320508, 0.0), (-0.5432109, 0.3141593, 0.8660254, 0.0))]
        for s in _samples("0016A4B0"):
            for rows in views:
                for scale in ((1.1, 0.7, 1.3), (3.3333333, 0.1, 0.9), (0.30103, 2.7182817, 1.4142135)):
                    for n_lights in (1, 2, 3):
                        for apply_view in (0, 1):
                            with self.subTest(sample=s, view=rows[0][0], scale=scale, lights=n_lights, apply_view=apply_view):
                                tc = TestCase.from_sample("0016A4B0", s, ensure_vu0=True)
                                light = tc.st["gpr"][6] & M32
                                tc.write_u8(light + 0x90, n_lights)
                                tc.write_u8(light + 0x91, 1)
                                tc.write_u8(light + 0x93, 1)
                                for k, v in enumerate(scale):
                                    tc.write_f32(light + 0x80 + 4 * k, v)
                                for r, row in enumerate(((0.3, 0.6, 0.7, 0.0), (-0.8, 0.1, 0.55, 0.0), (0.2, -0.9, 0.35, 0.0))):
                                    for k, v in enumerate(row):
                                        tc.write_f32(light + 16 * r + 4 * k, v)
                                tc.set_reg(5, tc.alloc_mat4([*rows, (123.456, -7.89, 45.678, 1.0)]))
                                tc.set_reg(7, apply_view)
                                self.assertOracleMatch("0016A4B0", tc, must_reach=(0x16A4CC, 0x16A55C))

    def test_00162E20_vrsqrt_normal(self):
        """The wall normal is nx/nz times vrsqrt(len^2) (round-toward-zero divide), not 1/sqrt. The harvested samples (s100..) hit a wall;
        the hit edge is then stretched about its midpoint (keeps the crossing) and flipped, so len^2 takes many roundings."""
        reached = {}
        for s in _samples("00162E20"):
            tc = TestCase.from_sample("00162E20", s)
            with self.subTest(sample=s, case="recorded"):
                self.assertOracleMatch("00162E20", tc, max_insns=2_000_000)
            edge = run_oracle("00162E20", tc, max_insns=2_000_000).v0_32   # the edge the original hit
            if not edge or tc.st["gpr"][6] & M32 == 0:
                continue
            grid = tc.read_u32(tc.read_u32(GP_BASE + 0x7CC) + 0xC)
            verts = tc.read_u32(grid + 0x40)
            tc0 = TestCase.from_sample("00162E20", s)
            raw = bytes(tc0.st["ram"][edge:edge + 4])
            i0, i1 = raw[0] | raw[1] << 8, raw[2] | raw[3] << 8
            a = [tc0.read_f32(verts + 16 * i0 + 4 * c) for c in range(4)]
            b = [tc0.read_f32(verts + 16 * i1 + 4 * c) for c in range(4)]
            for k in (1.0, 1.0001, 1.37, 2.0, 3.1415927, 7.77, 1.5e3):
                for flip in (0, 1):
                    with self.subTest(sample=s, stretch=k, flip=flip):
                        tc = TestCase.from_sample("00162E20", s)
                        mid = [(a[c] + b[c]) / 2 for c in (0, 2)]
                        pa = [mid[j] + k * (a[c] - mid[j]) for j, c in enumerate((0, 2))]
                        pb = [mid[j] + k * (b[c] - mid[j]) for j, c in enumerate((0, 2))]
                        if flip:
                            pa, pb = pb, pa
                        for idx, p in ((i0, pa), (i1, pb)):
                            tc.write_f32(verts + 16 * idx + 0, p[0])
                            tc.write_f32(verts + 16 * idx + 8, p[1])
                        res = self.assertOracleMatch("00162E20", tc, max_insns=2_000_000)
                        reached[s] = reached.get(s, 0) + (0x16300C in res.orig_pcs)
        # the three harvested samples that hit a wall (s100, s102, s104) must exercise the normal; s101/s103/s105 are misses
        self.assertEqual(sorted(k for k, v in reached.items() if v > 0), ["s100.json", "s102.json", "s104.json"])

    def test_00158220_sum_order(self):
        """The squared length of the delta to the next waypoint is summed z2 + (x2 + y2), then + w2. The next waypoint is moved to
        different offsets from the target (including w, a tiny offset that skips the normalisation, and zero)."""
        offsets = ((0.3, 0.7, 0.1, 0.0), (1.0e-3, 2.5, -1234.5, 0.5), (-7.77, 0.0123, 3.3333, 0.9), (1e-7, 0.0, 0.0, 0.0),
                   (100.1, -200.2, 300.3, -400.4), (0.0, 0.0, 0.0, 0.0), (0.1, 0.2, 0.3, 0.4), (55.5, 0.005, -0.0007, 1.25e3),
                   (-3.0e4, 1.7e-2, 8.5, -0.3333333))
        rng = random.Random(0x158220)     # the order only shows in the last bit: add many offsets of mixed magnitude
        offsets += tuple(tuple(rng.uniform(-1, 1) * 10 ** rng.uniform(-2, 3) for _ in range(4)) for _ in range(40))
        for s in _samples("00158220"):
            for off in offsets:
                with self.subTest(sample=s, offset=off):
                    tc = TestCase.from_sample("00158220", s)
                    target = tc.st["gpr"][5] & M32
                    nxt = tc.read_u32(target + 0x54)
                    if nxt == 0:
                        nxt = tc.alloc(0x80, align=16, guard=16)
                        tc.write_u32(target + 0x54, nxt)
                    for k in range(4):
                        tc.write_f32(nxt + 0x30 + 4 * k, 0.0)
                        tc.write_f32(nxt + 0x10 + 4 * k, tc.read_f32(target + 0x10 + 4 * k) + tc.read_f32(target + 0x30 + 4 * k) + off[k])
                    self.assertOracleMatch("00158220", tc, max_insns=2_000_000, must_reach=(0x158348,))

    def test_0017ED20_builder_slot_stores(self):
        """The builder buffer slots written with s4 / s3 / s1 get their values after the builder call, as in the original (delay slots).
        The 4th argument (stored as s4) is also varied; every builder path is chosen by the config table, so nothing else is changed."""
        for s in _samples("0017ED20"):
            tc = TestCase.from_sample("0017ED20", s)
            a3 = tc.st["gpr"][7] & M32
            for v in (a3, 0, 1, 0xFFFFFFFF, 0x12345678, a3 + 0x10):
                with self.subTest(sample=s, a3=hex(v)):
                    tc = TestCase.from_sample("0017ED20", s)
                    tc.set_reg(7, v)
                    self.assertOracleMatch("0017ED20", tc, max_insns=2_000_000)

    def test_0017ED20_builder_paths(self):
        """Every builder path (config type 0x21 sub-object first, then 0x23, 0x1F, sub type 2/1/0): the descriptor bytes are varied."""
        pcs = set()
        for s in _samples("0017ED20"):
            for cfg in (0x21, 0x23, 0x1F, 0, 9, 0x1B):
                for sub in (0, 1, 2):
                    for a3 in (0, 0x12345678):
                        tc = TestCase.from_sample("0017ED20", s)
                        car = tc.st["gpr"][4] & M32
                        kind = tc.read_u32(car + 0xC0) & 0xFFFF
                        desc = GP_BASE + 0xA80 + (kind - 10000) * 8
                        tc.write_u8(desc + 2, cfg)
                        tc.write_u8(desc + 3, sub)
                        tc.set_reg(7, a3)
                        with self.subTest(sample=s, cfg=hex(cfg), sub=sub, a3=hex(a3)):
                            pcs |= self.assertOracleMatch("0017ED20", tc, max_insns=2_000_000).orig_pcs
        # the calls of 0017EBB0, 0017EB40 (0x23 / 0x1F), 0017E970 and 0017EAC0
        self.assertLessEqual({0x17EE68, 0x17EE98, 0x17EED4, 0x17EF2C, 0x17EF54}, pcs)

    def test_real_pad_input(self):
        """scePadRead (0010EBF0) and the pad state machine run on real pad packets: the DMA buffers hold the packet, the state block the
        same pad id (no recorder stub)."""
        reach = {}
        for f in ("00173D30", "00122A00", "001A7650", "00164D80"):
            for s in _samples(f):
                for ident in (0x79, 0x73, 0x41):
                    for btn in (0xFFFF, 0xFFFE, 0xFFBF, 0xF7FF, 0x0000):
                        for stick in ((0x80,) * 4, (0, 0, 0, 0), (0xFF,) * 4, (0x40, 0xC0, 0x40, 0xC0), (0x10, 0xF0, 0xA0, 0x60),
                                      (0x56, 0xAB, 0x55, 0xAA), (0xC0, 0x40, 0xFE, 0x01)):
                            with self.subTest(func=f, sample=s, id=hex(ident), btn=hex(btn), stick=stick):
                                tc = TestCase.from_sample(f, s)
                                pkt = bytes([0, ident, btn >> 8, btn & 0xFF, *stick]) + bytes(range(12))
                                for port in (0, 1):
                                    dma = tc.read_u32(0x1FA090 + port * 0x70)
                                    if 0x100000 <= dma < 0x2000000:
                                        for b in (dma, dma + 0x80):
                                            tc.write_bytes(b, pkt)
                                    tc.write_u8(0x1EF391 + port * 0x2C, ident)
                                tc.write_u8(0x1EF38D, btn & 1 ^ 1)   # sticks also drive the d-pad bits (00122A00)
                                reach.setdefault(f, set()).update(self.assertOracleMatch(f, tc, max_insns=2_000_000).orig_pcs)
        self.assertIn(0x10EBF0 + 0x54, reach["00122A00"])   # the real scePadRead copied a packet


if __name__ == "__main__":
    unittest.main()
