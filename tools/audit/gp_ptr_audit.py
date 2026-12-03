"""Audit: a gp-relative global used in C as an ARRAY / by address (extern T D_0000XXXX[] or &D_0000XXXX)
while the function's asm only ever LOADS a word from that gp offset (`lw r, X($gp)` and never `addiu r, $gp, X`):
the global holds a POINTER. Also the reverse: C dereferences D_0000XXXX as a pointer while the asm only takes its
address.
Usage: python tools/audit/gp_ptr_audit.py [ADDR...]"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from ps2tr import binary, names  # noqa: E402

GP = 0x1F16F0
COMMENTS = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)
args = [a.upper() for a in sys.argv[1:] if not a.startswith("--")]
IMG = binary.image()
FUNCS = binary.functions()

if args:
    targets = [(int(a, 16), names.source_path(a)) for a in args]
else:
    targets = names.all_source_paths()


def gp_off(name_hex: int) -> int:
    """D_0000XXXX names: XXXX is the gp offset (signed 16-bit); D_001EXXXX/D_001FXXXX: absolute -> offset."""
    if name_hex < 0x10000:
        return name_hex - 0x10000 if name_hex & 0x8000 else name_hex
    return name_hex - GP


n = 0
for addr, c_path in targets:
    fn = FUNCS.get(addr)
    if fn is None or not c_path.exists():
        continue
    src = COMMENTS.sub("", names.read_canonical(c_path))
    if "naked" in src and "__asm__" in src:
        continue
    loads, addrs = set(), set()
    data = IMG.read(fn.start, fn.size)
    for off_b in range(0, len(data) - (len(data) % 4), 4):
        w = int.from_bytes(data[off_b:off_b + 4], "little")
        op, rs, imm = w >> 26, (w >> 21) & 31, w & 0xFFFF
        if rs != 28:
            continue
        v = imm - 0x10000 if imm & 0x8000 else imm
        if op in (0x23, 0x37):          # lw / ld
            loads.add(v)
        elif op == 0x09:                # addiu r, $gp, X
            addrs.add(v)
    bad = []
    for m in re.finditer(r"extern\s+[\w\s*]+?\bD_(0000[0-9A-Fa-f]{4})\s*\[", src):
        off = gp_off(int(m.group(1), 16))
        if off in loads and off not in addrs and not any(0 < off - a < 0x40 for a in addrs):
            bad.append(f"D_{m.group(1)}[] but asm does lw {off:#x}($gp) (pointer)")
    for m in re.finditer(r"extern\s+[\w\s]*\*\s*D_(0000[0-9A-Fa-f]{4})\s*;", src):
        off = gp_off(int(m.group(1), 16))
        if off in addrs and off not in loads:
            bad.append(f"*D_{m.group(1)} but asm does addiu r,$gp,{off:#x} (array)")
    if bad:
        n += 1
        print(f"{addr:08X}: " + "; ".join(bad))
print(f"{n} functions flagged")
