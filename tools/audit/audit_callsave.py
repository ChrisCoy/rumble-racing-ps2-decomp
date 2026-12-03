"""For every NAKED function (verbatim original code) and every `jal T` in it: find caller-saved registers that the
code after the call reads before writing (incl. args consumed by a following jal). If the ORIGINAL T (transitively)
never writes that register, the naked caller relies on T preserving it; a GCC-compiled C version of T may not.

usage: audit_callsave.py [FUNC ...]   (default: all naked functions)
"""
import re, sys, pathlib
from functools import lru_cache
ROOT = pathlib.Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
from ps2tr import binary, names

IMG = binary.image()
FUNCS = binary.functions()

def is_naked(a):
    p = names.source_path(a)
    return p.exists() and "__attribute__((naked))" in p.read_text("utf-8", errors="ignore")

def is_c(a):
    p = names.source_path(a)
    return p.exists() and not is_naked(a)

def words(fn):
    data = IMG.read(fn.start, fn.size)
    return [int.from_bytes(data[i:i + 4], "little") for i in range(0, len(data) - len(data) % 4, 4)]

G = lambda r: ("g", r)
F = lambda r: ("f", r)

def decode(w):
    """-> (reads:set, writes:set, kind, target)  kind in None|'br'|'j'|'jal'|'jr'|'jalr'|'brl'"""
    op = w >> 26; rs = (w >> 21) & 31; rt = (w >> 16) & 31; rd = (w >> 11) & 31; fn = w & 63
    fs = (w >> 11) & 31; ft = rt; fd = (w >> 6) & 31
    R, W = set(), set()
    kind, tgt = None, None
    if op == 0:
        if fn in (0, 2, 3, 0x38, 0x3A, 0x3B, 0x3C, 0x3E, 0x3F): R |= {G(rt)}; W |= {G(rd)}
        elif fn in (4, 6, 7, 0x14, 0x16, 0x17): R |= {G(rs), G(rt)}; W |= {G(rd)}
        elif fn == 8: R |= {G(rs)}; kind = "jr"
        elif fn == 9: R |= {G(rs)}; W |= {G(rd)}; kind = "jalr"
        elif fn in (0xA, 0xB): R |= {G(rs), G(rt), G(rd)}; W |= {G(rd)}
        elif fn in (0x10, 0x12, 0x28): W |= {G(rd)}
        elif fn in (0x11, 0x13, 0x29): R |= {G(rs)}
        elif fn in (0x18, 0x19): R |= {G(rs), G(rt)}; W |= {G(rd)}
        elif fn in (0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F) or 0x30 <= fn <= 0x36: R |= {G(rs), G(rt)}
        elif 0x20 <= fn <= 0x2F: R |= {G(rs), G(rt)}; W |= {G(rd)}
    elif op == 1:
        R |= {G(rs)}; kind = "br" if (rt & 2) == 0 else "brl"
        if rt in (0x10, 0x11, 0x12, 0x13): W |= {G(31)}
    elif op == 2: kind = "j"
    elif op == 3: kind = "jal"; tgt = (w & 0x03FFFFFF) << 2
    elif op in (4, 5): R |= {G(rs), G(rt)}; kind = "br"
    elif op in (6, 7): R |= {G(rs)}; kind = "br"
    elif op in (0x14, 0x15): R |= {G(rs), G(rt)}; kind = "brl"
    elif op in (0x16, 0x17): R |= {G(rs)}; kind = "brl"
    elif op in (8, 9, 0xA, 0xB, 0xC, 0xD, 0xE, 0x18, 0x19): R |= {G(rs)}; W |= {G(rt)}
    elif op == 0xF: W |= {G(rt)}
    elif op in (0x1A, 0x1B, 0x22, 0x26): R |= {G(rs), G(rt)}; W |= {G(rt)}
    elif op == 0x1C:  # MMI
        if fn in (0x08, 0x09, 0x28, 0x29): R |= {G(rs), G(rt)}; W |= {G(rd)}
        elif fn == 0x04: R |= {G(rs)}; W |= {G(rd)}
        elif fn in (0x10, 0x12, 0x30): W |= {G(rd)}
        elif fn in (0x11, 0x13, 0x31): R |= {G(rs)}
        elif fn in (0x34, 0x36, 0x37, 0x3C, 0x3E, 0x3F): R |= {G(rt)}; W |= {G(rd)}
        elif fn in (0x1A, 0x1B): R |= {G(rs), G(rt)}
        else: R |= {G(rs), G(rt)}; W |= {G(rd)}
    elif op in (0x1E, 0x20, 0x21, 0x23, 0x24, 0x25, 0x27, 0x37): R |= {G(rs)}; W |= {G(rt)}
    elif op in (0x1F, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x3F): R |= {G(rs), G(rt)}
    elif op in (0x2F, 0x33, 0x36, 0x3E): R |= {G(rs)}
    elif op == 0x31: R |= {G(rs)}; W |= {F(ft)}
    elif op == 0x39: R |= {G(rs), F(ft)}
    elif op == 0x10:
        if rs == 0: W |= {G(rt)}
        elif rs == 4: R |= {G(rt)}
    elif op == 0x11:
        if rs == 0: R |= {F(fs)}; W |= {G(rt)}
        elif rs == 2: W |= {G(rt)}
        elif rs == 4: R |= {G(rt)}; W |= {F(fs)}
        elif rs == 6: R |= {G(rt)}
        elif rs == 8: kind = "br" if (rt & 2) == 0 else "brl"
        elif rs == 16:
            if fn in (0, 1, 2, 3, 0x16, 0x1C, 0x1D, 0x28, 0x29): R |= {F(fs), F(ft)}; W |= {F(fd)}
            elif fn == 4: R |= {F(ft)}; W |= {F(fd)}
            elif fn in (5, 6, 7, 0x24): R |= {F(fs)}; W |= {F(fd)}
            elif fn in (0x18, 0x19, 0x1A, 0x1E, 0x1F) or fn >= 0x30: R |= {F(fs), F(ft)}
        elif rs == 20: R |= {F(fs)}; W |= {F(fd)}
    elif op == 0x12:
        if rs in (1, 2): W |= {G(rt)}
        elif rs in (5, 6): R |= {G(rt)}
        elif rs == 8: kind = "br" if (rt & 2) == 0 else "brl"
    R.discard(G(0)); W.discard(G(0))
    return R, W, kind, tgt

CALLER_SAVED = {G(r) for r in list(range(1, 16)) + [24, 25]} | {F(r) for r in range(0, 20)}
ARGS = {G(4), G(5), G(6), G(7), G(8), G(9), G(10), G(11)} | {F(r) for r in range(12, 20)}

def func_of(a):
    return FUNCS.get(a)

@lru_cache(maxsize=None)
def may_write(a, depth=0):
    """All registers original function at a may write (transitively). None = unknown (jalr / missing)."""
    fn = func_of(a)
    if fn is None or depth > 12:
        return None
    out = set()
    for w in words(fn):
        R, W, kind, tgt = decode(w)
        out |= W
        if kind == "jalr":
            return None
        if kind == "jal":
            sub = may_write(tgt, depth + 1)
            if sub is None:
                return None
            out |= sub
    return frozenset(out)

@lru_cache(maxsize=None)
def live_in(a):
    """Arg registers read before written from the entry of original function a (path-insensitive, bounded)."""
    fn = func_of(a)
    if fn is None:
        return frozenset(ARGS)
    ws = words(fn)
    return frozenset(scan(ws, fn.start, 0, frozenset(), 120, set(), calls_args=False) & ARGS)

def scan(ws, base, idx, written, budget, seen, calls_args=True, origin=None):
    """Registers read-before-written starting at instruction idx (DFS over branches). Returns set of regs."""
    reads = set()
    stack = [(idx, written, budget)]
    while stack:
        i, wr, b = stack.pop()
        while 0 <= i < len(ws) and b > 0:
            key = (i, wr)
            if key in seen:
                break
            seen.add(key)
            R, W, kind, tgt = decode(ws[i])
            for r_ in (R - wr):
                WHERE.setdefault(r_, base + 4 * i)
            reads |= (R - wr)
            if kind in ("br", "brl", "j", "jal", "jr", "jalr"):
                # delay slot
                if i + 1 < len(ws):
                    R2, W2, _, _ = decode(ws[i + 1])
                    if kind != "brl":
                        reads |= (R2 - wr - W)
                wr2 = wr | W | (decode(ws[i + 1])[1] if i + 1 < len(ws) and kind != "brl" else set())
                if kind == "jal":
                    if calls_args:
                        reads |= (live_in(tgt) - wr2)
                    return reads  # stop at the next call (its clobbers end the window)
                if kind in ("jr", "jalr"):
                    if kind == "jalr" and calls_args:
                        pass  # indirect callee: args are set explicitly by the caller
                    if kind == "jr":
                        reads |= ({G(2), G(3), F(0), F(1)} - wr2) if False else set()
                    return reads if kind == "jr" else reads
                off = ws[i] & 0xFFFF
                off = off - 0x10000 if off & 0x8000 else off
                t = i + 1 + off if kind in ("br", "brl") else (((ws[i] & 0x03FFFFFF) << 2) - base) // 4
                wr2 = frozenset(wr2)
                if kind == "j" or (ws[i] >> 16) == 0x1000:  # j / b (beq $0,$0): no fall-through
                    i, wr, b = t, wr2, b - 2
                    continue
                stack.append((t, wr2, b - 2))
                if kind == "brl":  # not taken: delay slot nullified
                    i, wr, b = i + 2, wr, b - 2
                else:
                    i, wr, b = i + 2, wr2, b - 2
                continue
            wr = frozenset(wr | W)
            i += 1
            b -= 1
    return reads

WHERE = {}
targets = [int(x, 16) for x in sys.argv[1:]] or sorted(a for a in FUNCS if is_naked(a))
nhits = 0
for a in targets:
    fn = FUNCS[a]
    ws = words(fn)
    cw = [int(x, 16) for x in re.findall(r"\.word 0x([0-9a-fA-F]+)", names.source_path(a).read_text("utf-8", errors="ignore"))]
    if len(cw) == len(ws):
        ws = cw  # the naked copy as actually built (includes intentional reload fixes)
    else:
        print(f"# {a:08X}: candidate has {len(cw)} words vs {len(ws)} original; using original")
    for i, w in enumerate(ws):
        R, W, kind, tgt = decode(w)
        if kind != "jal" or not is_c(tgt):
            continue
        WHERE.clear()
        reads = scan(ws, fn.start, i + 2, frozenset(), 60, set())
        reads &= CALLER_SAVED
        reads -= {G(2), F(0)}  # return values
        if not reads:
            continue
        mw = may_write(tgt)
        for r in sorted(reads):
            name = f"${'f' if r[0] == 'f' else 'r'}{r[1]}"
            if mw is None:
                status = "callee-unknown(jalr)"
            elif r in mw:
                status = "orig-may-write"
            else:
                status = "ORIG-PRESERVES"
            if status == "orig-may-write":
                continue
            nhits += 1
            print(f"{a:08X} @ {fn.start + 4 * i:08X} jal {tgt:08X}: reads {name} after call (first read @ {WHERE.get(r, 0):08X})  [{status}]")
print("hits:", nhits)
