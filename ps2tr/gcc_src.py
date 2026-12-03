"""Source preprocessing applied before every GCC compile (see ps2tr/compiler.py).

ps2dev GCC folds and parses floating constants with the R5900 single format, which rounds
toward zero, so a decimal literal such as 1.0804334124e-05f becomes 0x37354442 instead of the
IEEE nearest 0x37354443 that the original binary uses. Exact hexadecimal float
literals are not rounded, so every decimal float literal is rewritten to the hex spelling of
its IEEE round-to-nearest value before compiling.
"""

import re
import struct

# decimal floating literal: needs a '.' or an exponent; not part of an identifier / hex number
_LIT = re.compile(r"(?<![\w.])((?:\d+\.\d*|\.\d+)(?:[eE][+-]?\d+)?|\d+[eE][+-]?\d+)([fFlL]?)(?![\w.])")
_SKIP = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', re.S)


def _f32(x: float) -> float:
    return struct.unpack("<f", struct.pack("<f", x))[0]


def _hex(v: float, suffix: str) -> str:
    if v == 0.0:
        return ("-" if str(v).startswith("-") else "") + "0.0" + suffix
    return v.hex() + suffix


def _rewrite(m: re.Match) -> str:
    text, suf = m.group(1), m.group(2)
    d = float(text)
    if suf in ("f", "F"):
        return _hex(_f32(d), "f")
    if suf in ("l", "L"):
        return m.group(0)
    f = _f32(d)
    # an unsuffixed literal that is a printed float (decompiler output): keep the float value exactly
    if f != 0.0 and abs(f - d) <= abs(d) * 1e-7:
        return _hex(f, "")
    return _hex(d, "")


def fix_float_literals(src: str) -> str:
    out, pos = [], 0
    for sm in _SKIP.finditer(src):
        out.append(_LIT.sub(_rewrite, src[pos:sm.start()]))
        out.append(sm.group(0))
        pos = sm.end()
    out.append(_LIT.sub(_rewrite, src[pos:]))
    return "".join(out)
