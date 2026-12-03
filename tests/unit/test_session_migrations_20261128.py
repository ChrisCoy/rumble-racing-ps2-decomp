"""Synthetic oracle tests for functions migrated from naked asm on 2026-11-28 whose recorded samples miss
large parts of the code.

- 0017ED20 (car body builder): the 0x21 / 0x23 / 0x1F and sub-type 1/2 builder branches.
- 00180240 (area-of-effect damage): the per-entity damage loop (0x001805A0..0x0018088C, 188 insns) never ran in
  any recording. Cases cover distance culling, both line-of-sight probes, id/team/flag filters, NULL slots, the
  attacker-recording table (id == filter, second slot, full table, disabled) and the state != 1 path.
"""
from __future__ import annotations

import unittest

from tests.oracle import OracleTestCase, TestCase

GP = 0x001F16F0


def ret(tc, addr, val=0):
    tc.write_u32(addr, 0x03E00008)
    tc.write_u32(addr + 4, 0x24020000 | (val & 0xFFFF))


def seq_ret(tc, addr, values):
    """stub returning values[k] on the k-th call (sticks at the last one)"""
    ctr = tc.alloc(16, align=16)
    tbl = tc.alloc(len(values) * 4, align=4)
    for i, v in enumerate(values):
        tc.write_u32(tbl + i * 4, v & 0xFFFFFFFF)
    mx = len(values) - 1
    code = [0x3C080000 | (ctr >> 16), 0x35080000 | (ctr & 0xFFFF), 0x8D090000,
            0x292A0000 | mx, 0x11400002, 0x00000000, 0x252B0001, 0xAD0B0000, 0x00094880,
            0x3C0C0000 | (tbl >> 16), 0x358C0000 | (tbl & 0xFFFF), 0x01896021,
            0x8D820000, 0x03E00008, 0x00000000]
    for i, w in enumerate(code):
        tc.write_u32(addr + i * 4, w)


def entity(tc, x, z, ent_id, team, flags=0, state=1, extra_idx=1, rot=0.5):
    e = tc.alloc(0x180, align=16)
    for i, v in enumerate((0.0, 0.0, 1.0, 0.0)):      # dir
        tc.write_f32(e + 0x30 + 4 * i, v)
    for i, v in enumerate((x, 0.0, z, 1.0)):          # pos
        tc.write_f32(e + 0x40 + 4 * i, v)
    tc.write_f32(e + 0x74, rot)
    tc.write_u16(e + 0xC0, ent_id)
    tc.write_u8(e + 0xC6, state)
    tc.write_u8(e + 0xC8, team)
    tc.write_u32(e + 0x120, flags)
    ex = tc.alloc(16, align=4)
    tc.write_u8(ex, extra_idx)
    tc.write_u32(e + 0x158, ex)
    return e


def case(effect_type, info, los, ents, disabled=0, n21d0=1, attacker_id=None, count_slot=0):
    tc = TestCase.synthetic(load_vu0=True)
    for a in (0x001A9C80, 0x0012FB80, 0x00131150, 0x001AC1C0, 0x0017FDB0, 0x001D42A0):
        ret(tc, a, 0)
    seq_ret(tc, 0x00134230, [0x00300000])
    seq_ret(tc, 0x00162E20, los)
    origin = tc.alloc_vec4(1.0, 0.0, 2.0, 1.0)
    ctx = tc.alloc(0x60, align=16)
    tc.write_u32(ctx + 0x3C, 0xABCD)
    if info is not None:
        inf = tc.alloc(0xD0, align=16)
        tc.write_u16(inf + 0xC0, info[0])
        tc.write_u8(inf + 0xC8, info[1])
        tc.write_u32(ctx + 0x48, inf)
    arr = tc.alloc(4 * 16, align=4)
    built = [entity(tc, *e) if e is not None else 0 for e in ents]
    for i, e in enumerate(built):
        tc.write_u32(arr + 4 * i, e)
    tc.write_u32(GP + 2944, len(built))          # D_001F2270 count
    for i in range(16):
        tc.write_u32(GP + 2960 + 4 * i, tc.read_u32(arr + 4 * i))   # D_001F2280[] (inline array)
    gs = tc.alloc(0x40, align=16)
    tc.write_u32(gs + 0x2C, disabled)
    tc.write_u32(GP + 2768, gs)                  # D_001F21C0
    tc.write_u32(GP + 2784, n21d0)               # D_001F21D0
    att = entity(tc, 50.0, 50.0, attacker_id if attacker_id is not None else 0x7777, 9, extra_idx=2)
    tc.write_u32(GP + 2992, att)                 # D_001F22A0
    tc.write_u32(GP + 2996, att)                 # D_001F22A4
    tc.write_u32(GP + 4320 + 4 * 2, count_slot)  # D_001F27D0[2]
    for t in range(12):                          # D_001EB7E0[type*3]
        tc.write_s32(GP - 24336 + 12 * t, 40 + t)
    tc.set_args(origin, effect_type, ctx)
    return tc



CASES_00180240 = [
    ("near, no info, LOS clear", case(0, None, [0], [(1.2, 2.1, 5, 1), (4.0, 2.0, 6, 2)])),
    ("LOS blocked both", case(0, None, [1, 1], [(4.0, 2.0, 6, 2)])),
    ("LOS blocked then clear", case(7, None, [1, 0], [(4.0, 6.0, 6, 2)])),
    ("same id / same team / flag 0x100", case(2, (5, 3), [0], [(1.5, 2, 5, 1), (1.5, 2, 6, 3), (1.5, 2, 7, 4, 0x100), (1.5, 2, 8, 4)])),
    ("far + NULL slot", case(0, None, [0], [(30.0, 30.0, 6, 2), None, (2.0, 3.0, 9, 2)])),
    ("record attacker 22A0 (id == filter)", case(0, (0x1234, 3), [0], [(1.1, 2.0, 6, 2)], attacker_id=0x1234)),
    ("record attacker 22A4 (n21d0=2)", case(0, (0x1234, 3), [0], [(1.1, 2.0, 6, 2)], n21d0=2, attacker_id=0x1234)),
    ("attacker id differs", case(0, (0x1234, 3), [0], [(1.1, 2.0, 6, 2)], attacker_id=0x4321)),
    ("table full", case(7, (0x1234, 3), [0], [(1.1, 2.0, 6, 2)], attacker_id=0x1234, count_slot=16)),
    ("disabled", case(2, (0x1234, 3), [0], [(1.1, 2.0, 6, 2)], disabled=1, attacker_id=0x1234)),
    ("state != 1, other type", case(5, None, [0], [(1.0, 2.0, 6, 2, 0, 0), (3.0, 2.0, 7, 2)])),
]



# ---- 0017ED20 (car body builder): the 0x21 / 0x23 / 0x1F and sub-type 1/2 builder branches are unsampled ----
def ret32(tc, addr, val=0):
    if val & 0xFFFF0000:
        tc.write_u32(addr, 0x3C020000 | (val >> 16))
        tc.write_u32(addr + 4, 0x03E00008)
        tc.write_u32(addr + 8, 0x34420000 | (val & 0xFFFF))
    else:
        tc.write_u32(addr, 0x03E00008)
        tc.write_u32(addr + 4, 0x24020000 | val)


def build_17ed20(cfg_idx, sub_type, has_1b0=True):
    tc = TestCase.synthetic(load_vu0=True)
    sub_obj = tc.alloc(0x200, align=16)
    tc.write_u32(sub_obj + 0x1B0, 1 if has_1b0 else 0)
    ec = tc.alloc(0x100, align=16)
    e10 = tc.alloc(0x140, align=16)
    for i, v in enumerate((0.25, -1.5, 2.0, 1.0)):
        tc.write_f32(e10 + 0x120 + 4 * i, v)
    ent = tc.alloc(0x40, align=16)
    tc.write_u32(ent + 0x0C, ec)
    tc.write_u32(ent + 0x10, e10)
    for a in (0x00164570, 0x00168230, 0x0017EBB0, 0x0017EB40, 0x0017EAC0, 0x0017E970):
        ret32(tc, a, 0)
    ret32(tc, 0x0017F060, 0x11)
    ret32(tc, 0x0017F040, 0x22)
    ret32(tc, 0x0013F530, 0x77)
    for a in (0x0013F200, 0x0013ED00, 0x0013E6E0):
        ret32(tc, a, sub_obj)
    ret32(tc, 0x00145050, ent)
    car = tc.alloc(0x180, align=16)
    for i, v in enumerate((1.0, 2.0, 3.0, 1.0)):
        tc.write_f32(car + 0x40 + 4 * i, v)
    car_id = 10003
    tc.write_u16(car + 0xC0, car_id)
    tc.write_u8(car + 0xC6, 1)
    desc = GP + 0xA80 + (car_id - 10000) * 8
    tc.write_u8(desc + 2, cfg_idx)
    tc.write_u8(desc + 3, sub_type)
    tc.write_u8(desc + 1 + 2, 1)                 # descriptor[3] reused as palette sub-index
    cfg = GP - 27248 + cfg_idx * 28
    tc.write_u8(cfg + 11, 5)
    tc.write_u8(cfg + 12, 6)
    for k in range(4):
        tc.write_u8(cfg + 20 + k, 3 + k)
    items = 0
    for slot in (1, 4, 2):                       # linked list of mesh items
        it = tc.alloc(0x80, align=16)
        tc.write_s8(it + 0x6E, slot)
        tc.write_u32(it + 8, items)
        items = it
    p3 = tc.alloc_vec4(0.5, 0.0, -1.0, 0.0)
    tc.set_args(car, items, p3, 0x1234)
    return tc


CASES_0017ED20 = [
    ("0x21 then type 0", build_17ed20(0x21, 0)),
    ("0x23", build_17ed20(0x23, 1)),
    ("0x1F", build_17ed20(0x1F, 2)),
    ("type 1", build_17ed20(0x05, 1)),
    ("type 2, no palette", build_17ed20(0x06, 2, has_1b0=False)),
    ("type 0", build_17ed20(0x07, 0)),
]


class TestSessionMigrations20261128(OracleTestCase):

    def test_00180240_damage_loop(self):
        for name, tc in CASES_00180240:
            self.assertOracleMatch("00180240", tc, label=name)

    def test_0017ED20_builder_branches(self):
        for name, tc in CASES_0017ED20:
            self.assertOracleMatch("0017ED20", tc, label=name, ret_kind="int")


if __name__ == "__main__":
    unittest.main()
