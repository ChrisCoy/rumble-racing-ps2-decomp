"""Check every `extern ... func_X(...)` prototype in work/*/candidate.c against func_X's own definition.

EABI assigns int/pointer args to a0-a3,t0-t3 and float args to f12-f19 independently, so a caller's prototype must
have the same number of int and float args as the definition (the order between ints and floats does not matter).
Reports (and with --json writes work/proto_lint.json):
  KINDS        int/float counts differ (missing/extra args or float<->int confusion -> wrong registers)
  RET          declared return kind (void/int/float) differs
    python proto_lint.py [--json]
"""
import json
import re
import sys
from pathlib import Path

_REPO_ROOT = Path(__file__).resolve().parent.parent
if str(_REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(_REPO_ROOT))

from ps2tr import ROOT, names
from ps2tr.protos import kinds as _kinds

WORK = ROOT / "work"
EXT_RE = re.compile(r"extern\s+([\w\s\*]+?)\s*\b(func_[0-9A-Fa-f]{8})\s*\(([^)]*)\)\s*;")


def strip(t: str) -> str:
    """Comments removed, readable names mapped back to func_XXXXXXXX (the regexes below match address names)."""
    t = re.sub(r"/\*.*?\*/", " ", t, flags=re.S)
    return names.to_canonical(re.sub(r"//[^\n]*", " ", t))


def ret_kind(t: str) -> str:
    t = re.sub(r"\b(extern|static|inline|const|volatile)\b|__attribute__\s*\(\(.*?\)\)", " ", t).strip()
    if "*" in t:
        return "I"
    if re.search(r"\bvoid$", t):
        return "V"
    if re.search(r"\b(f32|float|double)$", t):
        return "F"
    return "I"


def definitions() -> dict:
    defs = {}
    for a, cand in names.all_source_paths():
        addr = f"{a:08X}"
        t = strip(cand.read_text("utf-8", errors="ignore"))
        m = re.search(r"(?:^|[;}\n])([^;{}()#]*?)\bfunc_" + addr + r"\s*\(([^)]*)\)\s*\{", t, re.I)
        if m:
            head = m.group(1).splitlines()[-1] if m.group(1).strip() else ""
            defs[addr] = (_kinds(m.group(2)), ret_kind(head), "naked" in head)
    return defs


def main() -> int:
    defs = definitions()
    issues = []
    for a, cand in names.all_source_paths():
        caller = f"{a:08X}"
        t = strip(cand.read_text("utf-8", errors="ignore"))
        for m in EXT_RE.finditer(t):
            callee = m.group(2)[5:].upper()
            if callee == caller or callee not in defs:
                continue
            dk, dr, naked = defs[callee]
            ck = _kinds(m.group(3))
            if dk is None or ck is None:
                continue
            cr = ret_kind(m.group(1))
            if naked and not dk:  # naked stubs often declared (void): no info about real args
                continue
            kind = None
            if (ck.count("I"), ck.count("F")) != (dk.count("I"), dk.count("F")):
                kind = "KINDS"
            elif cr != dr and not (dr == "V" or cr == "V"):
                kind = "RET"
            elif cr != dr and dr != "V" and cr == "V":
                pass  # caller ignores a return value: harmless
            if kind:
                issues.append({"caller": caller, "callee": callee, "kind": kind, "decl": "".join(ck) or "-",
                               "def": "".join(dk) or "-", "ret": f"{cr}/{dr}", "text": m.group(0)[:160]})
    from collections import Counter
    c = Counter(i["kind"] for i in issues)
    for i in issues:
        if "--quiet" not in sys.argv:
            print(f"{i['kind']:12} {i['caller']} -> {i['callee']}: decl {i['decl']} def {i['def']} ret {i['ret']}")
    print("summary:", dict(c), "callers affected:", len({i["caller"] for i in issues}))
    if "--json" in sys.argv:
        (WORK / "proto_lint.json").write_text(json.dumps(issues, indent=1))
    return 0


if __name__ == "__main__":
    sys.exit(main())
