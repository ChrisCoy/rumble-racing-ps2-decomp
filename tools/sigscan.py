"""Recover the TRUE argument registers of every original function by liveness analysis of the original R5900 code.

A function's parameters are the EABI argument registers live at its entry ($a0-$a3,$t0-$t3 = ints in order,
$f12-$f19 = floats in order). Calls use the callee's (iteratively computed) signature and clobber caller-saved
registers. Result: work/sigscan.json  {ADDR: {"ni": n_int_args, "nf": n_float_args}}  (counts = highest used + 1).

Then checks C definitions and every caller's extern prototype: declaring FEWER ints/floats than the function really
reads means garbage arguments (a real bug). More is harmless (unused trailing args).
    python sigscan.py            # scan + report
"""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

from elftools.elf.elffile import ELFFile

_REPO_ROOT = Path(__file__).resolve().parent.parent
if str(_REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(_REPO_ROOT))

from ps2tr import ROOT, load_config, names
from ps2tr.protos import kinds as _kinds

# register numbering: GPR 0..31, FPR 32..63, HI=64, LO=65, ACC(fpu)=66
F = 32
ARG_I = [4, 5, 6, 7, 8, 9, 10, 11]
ARG_F = [F + 12 + i for i in range(8)]
CALLER_SAVED = set(range(1, 16)) | {24, 25, 31, 64, 65, 66} | {F + i for i in range(20)}


def sx16(v):
    return v - 0x10000 if v & 0x8000 else v


def decode(w: int, pc: int):
    """-> (uses, defs, kind, target). kind: None | 'br' (cond branch) | 'bl' (likely) | 'j' | 'jal' | 'jr' | 'jalr'."""
    op, rs, rt, rd, sa, fn = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31, (w >> 6) & 31, w & 63
    imm = w & 0xFFFF
    U, D = set(), set()
    kind, tgt = None, None
    btgt = (pc + 4 + (sx16(imm) << 2)) & 0xFFFFFFFF
    if op == 0:
        if fn in (0, 2, 3, 56, 58, 59, 60, 62, 63):
            U |= {rt}; D |= {rd}
        elif fn in (4, 6, 7, 20, 22, 23):
            U |= {rs, rt}; D |= {rd}
        elif fn == 8:
            U |= {rs}; kind = "jr"
        elif fn == 9:
            U |= {rs}; D |= {rd}; kind = "jalr"
        elif fn in (10, 11):
            U |= {rs, rt, rd}; D |= {rd}
        elif fn in (12, 13, 15):
            U |= {3} if fn == 12 else set(); D |= {2} if fn == 12 else set()  # syscall args unknown: under-report
        elif fn == 16:
            U |= {64}; D |= {rd}
        elif fn == 18:
            U |= {65}; D |= {rd}
        elif fn in (17, 19):
            U |= {rs}; D |= {64 if fn == 17 else 65}
        elif fn in (24, 25, 26, 27, 28, 29, 30, 31):
            U |= {rs, rt}; D |= {64, 65, rd}
        elif fn == 40:
            D |= {rd}
        elif fn == 41:
            U |= {rs}
        elif fn >= 32:
            U |= {rs, rt}; D |= {rd}
    elif op == 1:
        U |= {rs}
        if rt in (0, 1, 2, 3, 16, 17, 18, 19):
            kind, tgt = ("bl" if rt in (2, 3, 18, 19) else "br"), btgt
            if rt >= 16:
                D |= {31}
    elif op in (2, 3):
        tgt = ((pc + 4) & 0xF0000000) | ((w & 0x3FFFFFF) << 2)
        kind = "j" if op == 2 else "jal"
        if op == 3:
            D |= {31}
    elif op in (4, 5, 20, 21):
        U |= {rs, rt}; kind, tgt = ("bl" if op >= 20 else "br"), btgt
    elif op in (6, 7, 22, 23):
        U |= {rs}; kind, tgt = ("bl" if op >= 20 else "br"), btgt
    elif 8 <= op <= 14 or op in (24, 25):
        U |= {rs}; D |= {rt}
    elif op == 15:
        D |= {rt}
    elif op == 16:  # cop0
        if rs == 0:
            D |= {rt}
        elif rs == 4:
            U |= {rt}
    elif op == 17:  # cop1
        fs, ft, fd = rd, rt, sa
        if rs == 0:
            U |= {F + fs}; D |= {rt}
        elif rs == 2:
            D |= {rt}
        elif rs == 4:
            U |= {rt}; D |= {F + fs}
        elif rs == 6:
            U |= {rt}
        elif rs == 8:
            kind, tgt = ("bl" if rt & 2 else "br"), btgt
        elif rs in (16, 20):
            if fn in (4,):            # sqrt fd, ft
                U |= {F + ft}; D |= {F + fd}
            elif fn in (5, 6, 7, 12, 13, 14, 15, 32, 36):
                U |= {F + fs}; D |= {F + fd}
            elif fn in (24, 25, 26):  # adda/suba/mula -> ACC
                U |= {F + fs, F + ft}; D |= {66}
            elif fn in (28, 29):      # madd/msub fd = ACC +- fs*ft
                U |= {F + fs, F + ft, 66}; D |= {F + fd}
            elif fn in (30, 31):
                U |= {F + fs, F + ft, 66}; D |= {66}
            elif fn >= 48:
                U |= {F + fs, F + ft}
            else:
                U |= {F + fs, F + ft}; D |= {F + fd}
    elif op == 18:  # cop2
        if not rs & 0x10:
            if rs in (1, 2):
                D |= {rt}
            elif rs in (5, 6):
                U |= {rt}
            elif rs == 8:
                kind, tgt = ("bl" if rt & 2 else "br"), btgt
    elif op in (26, 27):
        U |= {rs, rt}; D |= {rt}
    elif op == 28:  # MMI
        if fn in (16, 18):
            U |= {64 if fn == 16 else 65}; D |= {rd}
        elif fn in (17, 19):
            U |= {rs}; D |= {64 if fn == 17 else 65}
        else:
            U |= {rs, rt}; D |= {rd}
            if fn in (0, 1, 24, 25, 26, 27, 32, 33):
                D |= {64, 65}
    elif op in (30, 32, 33, 35, 36, 37, 39, 55):
        U |= {rs}; D |= {rt}
    elif op in (34, 38):
        U |= {rs, rt}; D |= {rt}
    elif op in (31, 40, 41, 42, 43, 44, 45, 46, 63):
        U |= {rs, rt}
    elif op == 49:
        U |= {rs}; D |= {F + rt}
    elif op == 57:
        U |= {rs, F + rt}
    elif op in (0x36, 0x3E, 47, 51):
        U |= {rs}
    U.discard(0); D.discard(0)
    return U, D, kind, tgt


def load_funcs():
    cfg = load_config()
    rows = [l.split(",") for l in Path(cfg["inputs"]["functions_csv"]).read_text().splitlines()[1:]]
    funcs = {}
    for r in rows:
        if len(r) >= 3 and r[1].startswith("0x"):
            funcs[int(r[1], 16)] = int(r[2], 16)
    with open(cfg["inputs"]["elf"], "rb") as f:
        seg = [s for s in ELFFile(f).iter_segments() if s.header.p_filesz > 0x1000][0]
        data, base = seg.data(), seg.header.p_vaddr
    return funcs, data, base


def analyze(start: int, end: int, data: bytes, base: int, sigs: dict) -> set:
    """Registers live at entry (only args are of interest)."""
    n = (end - start) // 4 + 1
    words = [int.from_bytes(data[start - base + 4 * i:start - base + 4 * i + 4], "little") for i in range(n)]
    dec = [decode(w, start + 4 * i) for i, w in enumerate(words)]
    live_in = [set() for _ in range(n + 2)]
    ret_live = {2, 3, F + 0, F + 1}  # values possibly returned

    def call_uses(tgt):
        s = sigs.get(tgt)
        if not s:
            return set()
        return set(ARG_I[:s["ni"]]) | set(ARG_F[:s["nf"]])

    def idx(a):
        i = (a - start) // 4
        return i if 0 <= i < n else None

    changed = True
    while changed:
        changed = False
        for i in range(n - 1, -1, -1):
            U, D, kind, tgt = dec[i]
            nxt = live_in[i + 1] if i + 1 < n else set()
            if kind in ("br", "bl", "j", "jal", "jr", "jalr"):
                # control transfer: the delay slot (i+1) executes first, then the successor(s)
                ds_U, ds_D = (dec[i + 1][0], dec[i + 1][1]) if i + 1 < n else (set(), set())
                after = set()
                if kind in ("br", "bl"):
                    ti = idx(tgt)
                    after |= live_in[ti] if ti is not None else ret_live
                    fall = live_in[i + 2] if i + 2 < n else set()
                    after |= fall
                elif kind == "j":
                    ti = idx(tgt)
                    after |= live_in[ti] if ti is not None else (call_uses(tgt) | ret_live)  # tail call
                elif kind == "jr":
                    after |= ret_live
                else:  # jal/jalr: callee reads its args, clobbers caller-saved
                    cont = live_in[i + 2] if i + 2 < n else set()
                    after |= (cont - CALLER_SAVED) | (call_uses(tgt) if kind == "jal" else set())
                after = (after - ds_D) | ds_U if i + 1 < n else after
                new = (after - D) | U
                if kind in ("br", "bl") and i + 1 < n:
                    pass
            else:
                prev_is_ctl = i > 0 and dec[i - 1][2] in ("br", "bl", "j", "jal", "jr", "jalr")
                if prev_is_ctl:
                    new = U | (nxt - D)  # value unused as a block start; recomputed via the branch
                else:
                    new = (nxt - D) | U
            if new != live_in[i]:
                live_in[i] = new; changed = True
    return live_in[0]


def is_varargs(s: int, e: int, data: bytes, base: int) -> bool:
    """printf-style: the prologue spills most of $a1..$t3 to the stack (va_list area)."""
    spilled = set()
    for i in range(min(24, (e - s) // 4 + 1)):
        w = int.from_bytes(data[s - base + 4 * i:s - base + 4 * i + 4], "little")
        op, rs, rt = w >> 26, (w >> 21) & 31, (w >> 16) & 31
        if op in (31, 43, 63) and rs == 29 and 5 <= rt <= 11:
            spilled.add(rt)
    return len(spilled) >= 5


def scan() -> dict:
    funcs, data, base = load_funcs()
    sigs: dict[int, dict] = {}
    varargs = {s for s, e in funcs.items() if base <= s and e < base + len(data) and is_varargs(s, e, data, base)}
    for _ in range(4):  # fixpoint over the call graph
        prev = json.dumps(sigs, sort_keys=True)
        for s, e in funcs.items():
            if s < base or e >= base + len(data):
                continue
            if s in varargs:  # fixed part unknown: assume the format/first argument only
                sigs[s] = {"ni": 1, "nf": 0, "varargs": True}
                continue
            li = analyze(s, e, data, base, sigs)
            ni = max([k + 1 for k, r in enumerate(ARG_I) if r in li] or [0])
            nf = max([k + 1 for k, r in enumerate(ARG_F) if r in li] or [0])
            sigs[s] = {"ni": ni, "nf": nf}
        if json.dumps(sigs, sort_keys=True) == prev:
            break
    out = {f"{k:08X}": v for k, v in sigs.items()}
    (ROOT / "work" / "sigscan.json").write_text(json.dumps(out, indent=0))
    return out


def strip(t):
    t = re.sub(r"/\*.*?\*/", " ", t, flags=re.S)
    return names.to_canonical(re.sub(r"//[^\n]*", " ", t))  # callers regex func_XXXXXXXX; sources may use readable names


def main() -> int:
    sigs = scan()
    work = ROOT / "work"
    bad_def, bad_decl = [], []
    for addr_i, cand in names.all_source_paths():
        a = f"{addr_i:08X}"
        t = strip(cand.read_text("utf-8", errors="ignore"))
        m = re.search(r"\bfunc_" + a + r"\s*\(([^)]*)\)\s*\{", t, re.I)
        if m and a in sigs and "naked" not in t[max(0, m.start() - 80):m.start()]:
            k = _kinds(m.group(1))
            if k is not None and (k.count("I") < sigs[a]["ni"] or k.count("F") < sigs[a]["nf"]):
                bad_def.append((a, "".join(k), sigs[a]))
        for d in re.finditer(r"extern\s+[\w\s\*]+?\bfunc_([0-9A-Fa-f]{8})\s*\(([^)]*)\)\s*;", t):
            callee = d.group(1).upper()
            k = _kinds(d.group(2))
            if callee in sigs and k is not None and (k.count("I") < sigs[callee]["ni"] or k.count("F") < sigs[callee]["nf"]):
                bad_decl.append((a, callee, "".join(k), sigs[callee]))
    for a, k, s in bad_def:
        print(f"DEF  {a}: C params {k or '-'} but original reads ni={s['ni']} nf={s['nf']}")
    for a, c, k, s in bad_decl:
        print(f"DECL {a} -> {c}: declared {k or '-'} but callee reads ni={s['ni']} nf={s['nf']}")
    print(f"summary: {len(bad_def)} definitions and {len(bad_decl)} caller declarations take fewer args than the original reads")
    (work / "sigscan_issues.json").write_text(json.dumps({"def": bad_def, "decl": bad_decl}, indent=0))
    return 0


if __name__ == "__main__":
    sys.exit(main())
