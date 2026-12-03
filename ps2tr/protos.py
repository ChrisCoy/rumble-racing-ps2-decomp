"""C prototype helpers shared by proto_lint.py and sigscan.py."""
import re

_FLOAT_RE = re.compile(r"^(const\s+)?(volatile\s+)?(f32|float|double)\b")


def kinds(params: str) -> list[str] | None:
    """'I'/'F' per parameter of a C parameter list ('I' = int/pointer register a0-a3,t0-t3; 'F' = float register
    f12-f19). None for varargs or 128-bit register args (not checked)."""
    ps = [p.strip() for p in params.split(",") if p.strip()]
    if not ps or ps == ["void"]:
        return []
    out = []
    for p in ps:
        if p == "..." or re.search(r"\b(u128|s128)\b", p) and "*" not in p:
            return None
        out.append("F" if _FLOAT_RE.match(p) and "*" not in p and "[" not in p else "I")  # arrays decay to pointers
    return out
