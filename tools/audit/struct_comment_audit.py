"""Audit: struct fields whose `/* +0xNN */` comment disagrees with the real layout GCC gives them (001A5B00: `obj`
commented +0x20 but laid out at +0x14 -> table stride 0x18 instead of 0x24, password/name letter grids missing).
For every work/ADDR/candidate.c, appends _Static_assert(offsetof(struct S, f) == 0xNN) for each commented field and
compiles with the ps2 GCC -fsyntax-only. Usage: python work/_struct_comment_audit.py [ADDR...]"""
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
from ps2tr import load_config, names  # noqa: E402

cfg = load_config()
GCC = cfg["compiler"]["gcc"]
INC = str((ROOT / "include").resolve())
args = [a for a in sys.argv[1:] if not a.startswith("--")]
targets = [(int(a, 16), names.source_path(a)) for a in args] or names.all_source_paths()
STRUCT = re.compile(r"(?:typedef\s+)?struct\s+(\w+)\s*\{(.*?)\}\s*(\w*)\s*;", re.S)
FIELD = re.compile(r"^\s*[\w\s\*]+?[\s\*](\w+)\s*(?:\[[^\]]*\])*\s*;\s*/\*\s*\+\s*(0x[0-9A-Fa-f]+|\d+)\b", re.M)
FIELD2 = re.compile(r"^\s*[\w\s\*]+?[\s\*](\w+)\s*(?:\[[^\]]*\])*\s*;\s*/\*\s*\+?\s*(0x[0-9A-Fa-f]+)\b", re.M)
REL = "--rel" in sys.argv
tmp = Path(tempfile.mkdtemp())
flagged = 0
for addr, c in targets:
    if not c.exists():
        continue
    src = c.read_text(errors="ignore")
    asserts = []
    for m in STRUCT.finditer(src):
        name, body = m.group(1), m.group(2)
        if "union" in body or "struct" in body.replace("struct " + name, ""):
            pass
        fields = [(f.group(1), int(f.group(2), 0)) for f in (FIELD2 if REL else FIELD).finditer(body)]
        if REL and len(fields) >= 2:   # offsets relative to the first commented field (stack-offset comments)
            f0, c0 = fields[0]
            for fn, off in fields[1:]:
                asserts.append(f'_Static_assert(__builtin_offsetof(struct {name}, {fn}) - __builtin_offsetof(struct {name}, {f0}) == {off - c0:#x}, '
                               f'"{name}.{fn} rel {off - c0:#x}");')
        elif not REL:
            for fn, off in fields:
                asserts.append(f'_Static_assert(__builtin_offsetof(struct {name}, {fn}) == {off:#x}, '
                               f'"{name}.{fn} {off:#x}");')
    if not asserts:
        continue
    t = tmp / f"{addr:08X}.c"
    t.write_text(src + "\n" + "\n".join(asserts) + "\n")
    p = subprocess.run([GCC, "-fsyntax-only", "-march=r5900", "-mabi=eabi", "-mlong32", "-msingle-float", "-mno-abicalls", "-G0",
                        "-DPS2_FULL_BUILD", f"-I{INC}", str(t)], capture_output=True, text=True)
    errs = [ln for ln in p.stderr.splitlines() if "static assertion failed" in ln or "static assert" in ln.lower()]
    if "--debug" in sys.argv: print(p.returncode, p.stderr[-800:])
    if errs:
        flagged += 1
        print(f"{addr:08X}: " + "; ".join(re.sub(r'.*static assertion failed: ', '', e) for e in errs[:6]))
print(f"{flagged} functions with layout/comment mismatches")
