"""REPORT ONLY: VU0 float registers (vf1..vf31) at function exit, original vs C. Never part of pass/fail.

The oracle does not compare VU registers, because GCC's C leaves others behind. They matter only when some caller reads a register
before writing it. This script
  1. decodes every COP2 instruction (and the vcallms microprograms) and computes, per register FIELD, which ones are live at each
     function's exit, for the original program and for the program made of the compiled candidates (C);
  2. replays the recorded samples and compares the live fields at exit.

    .venv/Scripts/python tests/vu_exit_report.py [--all] [FN ...]

Only a field that is live in BOTH programs is a hand-over that can go wrong ("REAL"): live only in the original means that the
reader's C no longer takes it from the register; live only in C means that a whole-register move (sqc2/qmfc2) copies a lane the
original does not use. Each function is replayed alone (its callees are the original's). Limits: an indirect call (jalr) may reach any function whose
address is stored in data or built by lui/addiu; jump tables are data words that point into the function. ACC, Q, I, VI and the
flags are not covered. A microprogram that cannot be decoded stops the script.
"""
from __future__ import annotations

import sys
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from ps2tr import binary  # noqa: E402
from tests.oracle import TestCase, default_vu0_mem, elf_base_ram, get_compiled_c, list_samples, run_oracle  # noqa: E402

FULL = (1 << 128) - 1


def bit(r: int, d: int) -> int:
    """mask of fields d (x=8 y=4 z=2 w=1) of vf r; vf0 is constant"""
    return 0 if r == 0 else d << (4 * r)


def _or(it):
    v = 0
    for x in it:
        v |= x
    return v


def _and(it):
    v = FULL
    for x in it:
        v &= x
    return v


def upper_rw(w: int):
    """(reads, writes) of an upper/FMAC op, or None"""
    d, ft, fs, fd, fn = (w >> 21) & 15, (w >> 16) & 31, (w >> 11) & 31, (w >> 6) & 31, w & 0x3F
    bc = 8 >> (w & 3)
    if fn < 0x1C:
        return bit(fs, d) | bit(ft, bc), bit(fd, d)
    if fn <= 0x27:
        return bit(fs, d), bit(fd, d)
    if fn in (0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2F):
        return bit(fs, d) | bit(ft, d), bit(fd, d)
    if fn == 0x2E:
        return bit(fs, 14) | bit(ft, 14), bit(fd, 14)
    if fn < 0x3C:
        return None
    o = (w & 3) | ((w >> 6 & 31) << 2)
    if o < 0x10 or 0x18 <= o <= 0x1B:
        return bit(fs, d) | bit(ft, bc), 0
    if 0x10 <= o <= 0x17 or o == 0x1D:
        return bit(fs, d), bit(ft, d)
    if o in (0x1C, 0x1E) or 0x20 <= o <= 0x27:
        return bit(fs, d), 0
    if o == 0x1F:
        return bit(fs, 14) | bit(ft, 1), 0
    if o in (0x28, 0x29, 0x2A, 0x2C, 0x2D):
        return bit(fs, d) | bit(ft, d), 0
    if o == 0x2E:
        return bit(fs, 14) | bit(ft, 14), 0
    if o == 0x2F:
        return 0, 0
    return None


def lower_rw(w: int):
    """special2 ops shared by macro mode and the micro lower slot"""
    d, ft, fs = (w >> 21) & 15, (w >> 16) & 31, (w >> 11) & 31
    fsf, ftf = 8 >> (w >> 21 & 3), 8 >> (w >> 23 & 3)
    o = (w & 3) | ((w >> 6 & 31) << 2)
    if o == 0x30:
        return bit(fs, d), bit(ft, d)
    if o == 0x31:   # mr32: x<-y y<-z z<-w w<-x
        return bit(fs, (d >> 1) | ((d & 1) << 3)), bit(ft, d)
    if o in (0x34, 0x36, 0x3D, 0x40, 0x41, 0x64):
        return 0, bit(ft, d)
    if o in (0x35, 0x37):
        return bit(fs, d), 0
    if o in (0x38, 0x3A):
        return bit(fs, fsf) | bit(ft, ftf), 0
    if o == 0x39:
        return bit(ft, ftf), 0
    if o in (0x3C, 0x42, 0x43):
        return bit(fs, fsf), 0
    if o in (0x3B, 0x3E, 0x3F, 0x7B):
        return 0, 0
    return None


def micro_summary(mic: bytes, start: int):
    """(upward exposed reads, must-writes, may-writes) of the microprogram at instruction index `start`"""
    info = {}
    work = [(start, None, False)]       # (pc, target of the branch whose delay slot this is, last instruction)
    while work:
        st = work.pop()
        if st in info:
            continue
        pc, forced, stop = st
        lo = int.from_bytes(mic[pc * 8:pc * 8 + 4], "little")
        up = int.from_bytes(mic[pc * 8 + 4:pc * 8 + 8], "little")
        a = upper_rw(up & 0x01FFFFFF)
        if a is None:
            raise ValueError(f"micro upper {up:08X} at {pc:#x}")
        r, wr = a
        tgt = []
        if not up & 0x80000000:         # I bit: the lower word is an immediate
            op = lo >> 25
            if op == 0:
                wr |= bit((lo >> 16) & 31, (lo >> 21) & 15)
            elif op == 1:
                r |= bit((lo >> 11) & 31, (lo >> 21) & 15)
            elif op == 0x40 and lo & 0x3F >= 0x3C:
                a = lower_rw(lo)
                if a is None:
                    raise ValueError(f"micro lower {lo:08X} at {pc:#x}")
                r |= a[0]
                wr |= a[1]
            elif op in (0x24, 0x25):
                raise ValueError(f"micro jr at {pc:#x}")
            elif 0x20 <= op <= 0x2F:
                imm = lo & 0x7FF
                imm -= 0x800 if imm & 0x400 else 0
                tgt = [(pc + 1 + imm) & 0x1FF]
                if op >= 0x28:
                    tgt.append((pc + 2) & 0x1FF)
        nxt = forced if forced is not None else (pc + 1) & 0x1FF
        if stop:
            succ = []
        elif up & 0x40000000:
            succ = [(nxt, None, True)]
        elif tgt:
            succ = [(nxt, t, False) for t in tgt]
        else:
            succ = [(nxt, None, False)]
        info[st] = (r, wr, succ)
        work += succ
    ue, must = {s: 0 for s in info}, {s: FULL for s in info}
    ch = True
    while ch:
        ch = False
        for s, (r, w, su) in info.items():
            a = r | (_or(ue[q] for q in su) & ~w)
            b = w | (_and(must[q] for q in su) if su else 0)
            if a != ue[s] or b != must[s]:
                ue[s], must[s], ch = a, b, True
    s0 = (start, None, False)
    return ue[s0], must[s0], _or(w for _, w, _ in info.values())


MICRO: dict[int, tuple] = {}


def micro(start: int):
    if start not in MICRO:
        MICRO[start] = micro_summary(default_vu0_mem()[0], start)
    return MICRO[start]


def cop2_rw(w: int, pc: int):
    """(reads, must-writes, may-writes, is a VU instruction)"""
    op, rs = w >> 26, (w >> 21) & 31
    if op == 0x36:
        m = bit((w >> 16) & 31, 15)
        return 0, m, m, True
    if op == 0x3E:
        return bit((w >> 16) & 31, 15), 0, 0, True
    if op != 0x12:
        return 0, 0, 0, False
    if rs == 1:
        return bit((w >> 11) & 31, 15), 0, 0, True
    if rs == 5:
        m = bit((w >> 11) & 31, 15)
        return 0, m, m, True
    if not rs & 16:
        return 0, 0, 0, False           # cfc2/ctc2/bc2
    f = w & 0x3F
    if f == 0x38:
        return (*micro((w >> 6) & 0x7FFF), True)
    if f == 0x39:
        raise ValueError(f"vcallmsr at {pc:08X}")
    if f in (0x30, 0x31, 0x32, 0x34, 0x35):
        return 0, 0, 0, False
    a = upper_rw(w) or (lower_rw(w) if f >= 0x3C else None)
    if a is None:
        raise ValueError(f"COP2 {w:08X} at {pc:08X}")
    return a[0], a[1], a[1], True


class Fn:
    """CFG of one function: ins[(pc, pending)] = [reads, must-writes, may-writes, successors, call target | "ind" | None, exit]"""

    def __init__(self, entry: int, code: dict[int, int], ranges: list[tuple[int, int]], words: set[int]):
        self.start, self.ins, self.vu = (entry, None), {}, False

        def inside(a):
            return a in code and any(lo <= a < hi for lo, hi in ranges)

        tables = [w for w in words if not w & 3 and inside(w)]
        todo = [self.start]
        while todo:
            node = todo.pop()
            if node in self.ins or node[0] not in code:
                continue
            pc, pend = node
            w = code[pc]
            r, m, y, vu = cop2_rw(w, pc)
            self.vu |= vu
            succ, call, ex = [], None, False
            if pend is not None:
                kind, arg = pend
                if kind == "goto":
                    succ = [(t, None) for t in arg]
                elif kind == "call":
                    succ, call = [(pc + 4, None)], arg
                elif kind == "tail":
                    call, ex = arg, True
                else:
                    ex = True
            else:
                op, sp, rs, rt = w >> 26, w & 0x3F, (w >> 21) & 31, (w >> 16) & 31
                br = pc + 4 + (((w & 0xFFFF) ^ 0x8000) - 0x8000) * 4
                jt = ((pc + 4) & 0xF0000000) | ((w & 0x3FFFFFF) << 2)
                d = pc + 4
                cop_br = op in (0x11, 0x12) and rs == 8
                if op == 3:
                    succ = [(d, ("call", jt))]
                elif op == 2:
                    succ = [(d, ("goto", (jt,)) if inside(jt) else ("tail", jt))]
                elif op == 0 and sp == 9:
                    succ = [(d, ("call", "ind"))]
                elif op == 0 and sp == 8:
                    succ = [(d, ("ret", 0) if rs == 31 else ("goto", tuple(tables)) if tables else ("tail", "ind"))]
                elif op == 1 and rt & 0x10 and rt < 0x14:       # bltzal/bgezal
                    succ = [(d, ("call", br)), (d, ("goto", (pc + 8,)))]
                elif op in (4, 5, 6, 7, 0x14, 0x15, 0x16, 0x17) or (op == 1 and rt < 4) or cop_br:
                    likely = op >= 0x14 if op not in (1, 0x11, 0x12) else bool(rt & 2)
                    t = (d, ("goto", (br,))) if inside(br) else (d, ("tail", br))
                    always = op == 4 and rs == rt
                    fall = [] if always else [(pc + 8, None)] if likely else [(d, ("goto", (pc + 8,)))]
                    succ = [t, *fall]
                else:
                    succ = [(pc + 4, None)]
            self.ins[node] = [r, m, y, succ, call, ex]
            todo += succ
        for v in self.ins.values():
            v[3] = [s for s in v[3] if s in self.ins]
        self.calls = [(n, v[4]) for n, v in self.ins.items() if v[4] is not None]
        self.order = sorted(self.ins, key=lambda n: n[0], reverse=True)
        self.own_may = _or(v[2] for v in self.ins.values())
        self.ue, self.must, self.may, self.tvu = 0, 0, self.own_may, self.vu


class Program:
    def __init__(self, fns: dict, taken: set):
        self.f, self.taken = fns, [t for t in taken if t in fns]
        self.callers = defaultdict(set)
        for a, f in fns.items():
            for _, t in f.calls:
                for g in (self.taken if t == "ind" else [t]):
                    self.callers[g].add(a)
        self._summaries()
        self._live()

    def callee(self, t):
        if t == "ind":
            c = [self.f[x] for x in self.taken]
            return _or(x.ue for x in c), _and(x.must for x in c) if c else 0, _or(x.may for x in c)
        x = self.f.get(t)
        return (x.ue, x.must, x.may) if x else (0, 0, 0)

    def _summaries(self):
        def spread(step):
            todo = set(self.f)
            while todo:
                a = todo.pop()
                if step(self.f[a]):
                    todo |= self.callers[a]

        def s_may(f):
            may, tvu = f.own_may, f.vu
            for _, t in f.calls:
                for g in (self.taken if t == "ind" else [t]):
                    if g in self.f:
                        may |= self.f[g].may
                        tvu |= self.f[g].tvu
            r = (may, tvu) != (f.may, f.tvu)
            f.may, f.tvu = may, tvu
            return r

        def s_must(f):
            if not f.tvu:
                return False
            cs = {n: self.callee(t)[1] for n, t in f.calls}
            must = {n: FULL for n in f.order}
            ch = True
            while ch:
                ch = False
                for n in f.order:
                    _, w, _, su, call, ex = f.ins[n]
                    b = 0 if ex or not su else _and(must[s] for s in su)
                    b = w | b | (cs[n] if call is not None else 0)
                    if b != must[n]:
                        must[n], ch = b, True
            r, f.must = must[f.start] != f.must, must[f.start]
            return r

        def s_ue(f):
            if not f.tvu:
                return False
            cs = {n: self.callee(t) for n, t in f.calls}
            ue = {n: 0 for n in f.order}
            ch = True
            while ch:
                ch = False
                for n in f.order:
                    r, w, _, su, call, ex = f.ins[n]
                    a = _or(ue[s] for s in su)
                    if call is not None:
                        a = cs[n][0] | (a & ~cs[n][1])
                    a = r | (a & ~w)
                    if a != ue[n]:
                        ue[n], ch = a, True
            r, f.ue = ue[f.start] != f.ue, ue[f.start]
            return r

        spread(s_may)
        for f in self.f.values():       # greatest fixpoint
            f.must = FULL if f.tvu else 0
        spread(s_must)
        spread(s_ue)

    def _live(self):
        self.live = defaultdict(int)
        self.readers = defaultdict(lambda: defaultdict(int))
        todo = set(self.f)
        while todo:
            a = todo.pop()
            f, out = self.f[a], self.live[a]
            if not f.calls or not (f.tvu or out):
                continue
            cs = {n: self.callee(t) for n, t in f.calls}
            lv = {n: 0 for n in f.order}
            ch = True
            while ch:
                ch = False
                for n in f.order:
                    r, w, _, su, call, ex = f.ins[n]
                    v = _or(lv[s] for s in su) | (out if ex else 0)
                    if call is not None:
                        v = cs[n][0] | (v & ~cs[n][1])
                    v = r | (v & ~w)
                    if v != lv[n]:
                        lv[n], ch = v, True
            for n, t in f.calls:
                _, _, _, su, _, ex = f.ins[n]
                v = _or(lv[s] for s in su) | (out if ex else 0)
                if not v:
                    continue
                for g in (self.taken if t == "ind" else [t]):
                    if g not in self.f:
                        continue
                    self.readers[g][a] |= v
                    if v & ~self.live[g]:
                        self.live[g] |= v
                        todo.add(g)


def names(mask: int) -> str:
    out = []
    for r in range(32):
        d = (mask >> (4 * r)) & 15
        if d:
            out.append(f"vf{r}." + "".join(c for c, b in zip("xyzw", (8, 4, 2, 1)) if d & b))
    return " ".join(out)


def words_of(data: bytes) -> list[int]:
    return [int.from_bytes(data[i:i + 4], "little") for i in range(0, len(data) - 3, 4)]


def load(which: str) -> tuple[Program, int]:
    funcs = binary.functions()
    lo, hi = min(funcs), max(f.end for f in funcs.values())
    code = {lo + i * 4: w for i, w in enumerate(words_of(binary.image().read(lo, hi - lo)))}
    data = {w for w in words_of(bytes(elf_base_ram()[hi & ~3:0x00250000])) if lo <= w < hi}
    taken = set(data)
    for pc, w in code.items():          # lui/addiu address pairs
        if w >> 26 == 0xF:
            rt, up = (w >> 16) & 31, (w & 0xFFFF) << 16
            for k in range(1, 12):
                v = code.get(pc + 4 * k, 0)
                if v >> 26 in (9, 0xD) and (v >> 21) & 31 == rt:
                    s = v & 0xFFFF
                    taken.add(up | s if v >> 26 == 0xD else (up + ((s ^ 0x8000) - 0x8000)) & 0xFFFFFFFF)
    fns, failed = {}, 0
    for a, f in funcs.items():
        segs = None
        if which == "C":
            try:
                segs, entry, _ = get_compiled_c(f"{a:08X}")
            except Exception:
                failed += 1
        if not segs:
            fns[a] = Fn(a, code, [(a, f.end)], data)
            continue
        cc, ranges = {}, []
        for va, raw in segs.items():
            cc.update((va + 4 * i, w) for i, w in enumerate(words_of(raw)))
            ranges.append((va, va + (len(raw) & ~3)))
        ws = set(cc.values())
        todo, done = [entry], {}
        while todo:                     # the function and its static helpers (private keys: the images overlap)
            t = todo.pop()
            if t in done:
                continue
            g = done[t] = Fn(t, cc, ranges, ws)
            todo += [u for _, u in g.calls if u in cc]
        for t, g in done.items():
            g.calls = [(n, (a if u == entry else a << 32 | u) if u in cc else u) for n, u in g.calls]
            fns[a if t == entry else a << 32 | t] = g
    return Program(fns, taken), failed


def main() -> None:
    show_all = "--all" in sys.argv
    only = {x.upper() for x in sys.argv[1:] if not x.startswith("-")}
    po, _ = load("orig")
    print(f"original: {len(po.f)} functions, {sum(f.vu for f in po.f.values())} with VU0 float instructions, "
          f"{len(po.taken)} reachable by jalr", flush=True)
    pc, failed = load("C")
    print(f"C       : {len(pc.f)} functions incl. static helpers, {sum(f.vu for f in pc.f.values())} with VU0 float instructions, "
          f"{failed} not compiled", flush=True)

    def key(k):
        return f"{k:08X}" if k < 1 << 32 else f"{k >> 32:08X}:{k & 0xFFFFFFFF:08X}"

    def paths(p, a, m):
        return ", ".join(f"{key(g)}[{names(v & m)}]" for g, v in sorted(p.readers[a].items()) if v & m)[:700] or "-"

    rows = [(a, po.live[a] & (po.f[a].may | pc.f[a].may), pc.live[a] & (po.f[a].may | pc.f[a].may)) for a in sorted(po.f)]
    rows = [r for r in rows if r[1] or r[2]]
    print("C functions that read a VF field before writing it (with VU instructions of their own):")
    for a in sorted(pc.f):
        f = pc.f[a]
        if f.vu and f.ue:
            o = po.f[a].ue if a in po.f else 0
            print(f"     {key(a)} {names(f.ue & o) or '(no lane the original reads)'}")
    print(f"functions that may write a VF field which is live at their exit: {len(rows)}; "
          f"live in the C program: {sum(1 for r in rows if r[2])}\n")
    tot = defaultdict(int)
    for a, m, mc in rows:
        fa = f"{a:08X}"
        if only and fa not in only:
            continue
        diff = used = bad = 0
        for sp in list_samples(fa)[:10]:
            try:
                res = run_oracle(fa, TestCase.from_sample(fa, sp.name, ensure_vu0=True), max_insns=2_000_000)
            except AssertionError:
                bad += 1
                continue
            if any("run error" in d for d in res.diffs):
                bad += 1
                continue
            used += 1
            for r in range(1, 32):
                for k in range(4):
                    if res.mo.vu.vf[r][k] != res.mc.vu.vf[r][k]:
                        diff |= bit(r, 8 >> k)
        both = m & mc
        st = ("no hand-over in C" if not both else "REAL DIFF" if diff & both else "no usable sample" if not used else "same")
        if both and not used and not (po.f[a].own_may | pc.f[a].own_may) & both:
            st = "no usable sample, but only its callees write the field"
        tot[st] += 1
        if show_all or only or diff & both or (both and st == "no usable sample"):
            print(f"{fa} {st}; {used} samples, {bad} unusable\n     live orig: {names(m) or '-'}\n     live in C: {names(mc) or '-'}\n"
                  f"     differ   : {names(diff & (m | mc)) or '-'}\n"
                  f"     REAL     : {names(diff & both) or '-'}")
            sel = diff & both or both or m | mc
            print("     original, live in callers:", paths(po, a, sel))
            print("     C, live in callers       :", paths(pc, a, sel), flush=True)
    print("\nsummary:", *(f"\n  {n:4d} {k}" for k, n in sorted(tot.items(), key=lambda kv: -kv[1])))


if __name__ == "__main__":
    main()
