"""Readable-name layer: the map between ps2recomp-style address names and human names, plus source paths.

Sources live under src/ (mapped by the `path` column of symbols/function_map.csv, falling back to
work/<ADDR>/candidate.c if unset) and may use readable identifiers. Right before GCC sees a source
(compiler.compile_c) every readable identifier is mapped back to its address name (`func_XXXXXXXX` /
`D_XXXXXXXX`), so the object files, the link, the trampolines and every tool keyed on address names
(build_full_elf.py, difftest, proto_lint ...) see exactly the symbols they always did. Renaming and
reorganizing files are therefore binary-neutral by construction; readable.py proves it.

Map files (CSV, key = `original`; the address is the real key, ps2recomp output is deterministic per binary):
    symbols/function_map.csv   one row per function     (func_XXXXXXXX)
    symbols/data_map.csv       optional, same schema     (D_XXXXXXXX)
A row whose `readable` column is empty is not renamed (the address name stays).
"""
import csv
import re
from functools import lru_cache
from pathlib import Path

from . import ROOT

SYMBOLS_DIR = ROOT / "symbols"
FUNCTION_MAP = SYMBOLS_DIR / "function_map.csv"
DATA_MAP = SYMBOLS_DIR / "data_map.csv"
MAP_FILES = (FUNCTION_MAP, DATA_MAP)
COLUMNS = ["original", "address", "size", "ghidra_name", "readable", "confidence", "status", "module", "path", "notes"]

CANON_RE = re.compile(r"^(?:func|D)_[0-9A-Fa-f]{8}$")
# One pass over the source: strings, char literals, comments and numbers are consumed whole (never renamed);
# anything else that looks like an identifier is a candidate for renaming.
TOKEN_RE = re.compile(
    r"\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'|//[^\n]*|/\*.*?\*/|\d[\w.]*|[A-Za-z_]\w*", re.S)
C_KEYWORDS = frozenset("""auto break case char const continue default do double else enum extern float for goto if inline int
long register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while
_Bool _Complex _Static_assert asm __asm__ __attribute__ __volatile__ __inline__ typeof __typeof__ __extension__
NULL true false bool""".split())


def read_rows(path: Path) -> list[dict]:
    if not path.exists():
        return []
    with path.open("r", encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))


def write_rows(path: Path, rows: list[dict]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_suffix(".tmp")
    with tmp.open("w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=COLUMNS, lineterminator="\n", extrasaction="ignore")
        w.writeheader()
        for r in sorted(rows, key=lambda r: (r["original"][:1] != "f", int(r["address"], 16))):
            w.writerow({c: r.get(c, "") for c in COLUMNS})
    tmp.replace(path)


@lru_cache(maxsize=4)
def _load(stamp: tuple) -> tuple[dict, dict, dict[int, Path]]:
    to_canon, to_read, paths = {}, {}, {}
    for p in MAP_FILES:
        for r in read_rows(p):
            rd, orig = (r.get("readable") or "").strip(), r["original"].strip()
            if rd and rd != orig:
                to_canon[rd] = orig
                to_read[orig] = rd
            rel = (r.get("path") or "").strip()
            if orig.startswith("func_") and rel:
                paths[int(r["address"], 16)] = ROOT / rel
    return to_canon, to_read, paths


def _tables() -> tuple[dict, dict, dict[int, Path]]:
    return _load(tuple(p.stat().st_mtime_ns if p.exists() else 0 for p in MAP_FILES))


def readable_to_canonical() -> dict:
    return _tables()[0]


def canonical_to_readable() -> dict:
    return _tables()[1]


def source_map() -> dict[int, Path]:
    """Map of function address (int) -> Path to its C source file."""
    return dict(_tables()[2])


def source_path(addr: int | str) -> Path:
    """Resolve the C source file for a function address (int or hex string like '00100008').

    Prefers the organized `path` from symbols/function_map.csv; falls back to work/<ADDR>/candidate.c.
    """
    a = int(addr, 16) if isinstance(addr, str) else int(addr)
    p = _tables()[2].get(a)
    if p is not None:
        return p
    return ROOT / "work" / f"{a:08X}" / "candidate.c"


def all_source_addrs() -> list[int]:
    """Sorted list of all function addresses that have a C source file on disk."""
    addrs = {a for a, p in _tables()[2].items() if p.exists()}
    work = ROOT / "work"
    if work.exists():
        for p in work.glob("*/candidate.c"):
            name = p.parent.name
            if len(name) == 8 and all(c in "0123456789ABCDEFabcdef" for c in name):
                addrs.add(int(name, 16))
    return sorted(addrs)


def all_source_paths() -> list[tuple[int, Path]]:
    """Sorted list of (addr, Path) for every function that has a C source file on disk."""
    return [(a, source_path(a)) for a in all_source_addrs()]


def substitute(text: str, table: dict) -> str:
    """Replace identifier tokens found in `table`; strings, comments and numbers are left alone."""
    if not table:
        return text

    def repl(m: re.Match) -> str:
        s = m.group(0)
        return table.get(s, s) if (s[0].isalpha() or s[0] == "_") else s

    return TOKEN_RE.sub(repl, text)


def to_canonical(text: str) -> str:
    """Source with readable names -> source with address names (what GCC compiles)."""
    return substitute(text, readable_to_canonical())


def to_readable(text: str) -> str:
    """Source with address names -> source with readable names (for showing code to humans/LLMs)."""
    return substitute(text, canonical_to_readable())


def identifiers(text: str) -> set[str]:
    """All identifier tokens outside strings/comments."""
    return {m.group(0) for m in TOKEN_RE.finditer(text) if m.group(0)[0].isalpha() or m.group(0)[0] == "_"}


def read_canonical(path: Path) -> str:
    """candidate.c as GCC will see it (for audit scripts that regex over `func_XXXXXXXX` / `D_XXXXXXXX`)."""
    return to_canonical(Path(path).read_text("utf-8", errors="ignore"))
