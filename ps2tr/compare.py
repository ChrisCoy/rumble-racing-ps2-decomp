"""Compare compiled output against the original function."""
import difflib
import re
from dataclasses import dataclass

from .binary import Insn, disasm

REG_RE = re.compile(r"\$(?:zero|at|v[01]|a[0-3]|t[0-9]|s[0-8]|k[01]|gp|sp|fp|ra|f\d+|\d+)\b")


def _strip(insns: list[Insn]) -> list[Insn]:
    while insns and insns[-1].word == 0:
        insns = insns[:-1]
    return insns


def _regless(i: Insn) -> str:
    return f"{i.mnemonic} " + REG_RE.sub("R", i.ops)


@dataclass
class Score:
    total: float
    exact: float
    regless: float
    mnemonic: float
    identical: bool
    n_orig: int
    n_cand: int
    diff: str


def _ratio(a, b):
    if not a and not b:
        return 1.0
    return difflib.SequenceMatcher(None, a, b, autojunk=False).ratio()


def compare(orig: list[Insn], cand_code: bytes, base: int) -> Score:
    o = _strip(orig)
    c = _strip(disasm(cand_code, base))
    ex = _ratio([i.word for i in o], [i.word for i in c])
    rl = _ratio([_regless(i) for i in o], [_regless(i) for i in c])
    mn = _ratio([i.mnemonic for i in o], [i.mnemonic for i in c])
    total = 0.4 * ex + 0.3 * rl + 0.3 * mn
    identical = [i.word for i in o] == [i.word for i in c]
    ol = [f"{i.text()}" for i in o]
    cl = [f"{i.text()}" for i in c]
    diff = "\n".join(difflib.unified_diff(ol, cl, "original", "candidate", lineterm="", n=2))
    return Score(total, ex, rl, mn, identical, len(o), len(c), diff)
