#!/usr/bin/env python
"""readable_try.py - does this spelling of a function compile to the SAME code as the baseline?

When `readable.py verify` fails after an edit (typically a struct overlay: GCC folds `mgr->fonts[i]` differently from
`*(u8 **)(p + (i << 2) + 0xC)`), use this to try several equivalent spellings quickly and read the asm diff, instead of
guessing. It compiles each candidate file with the project's own `compile_c` (same flags, same per-function opt level as
the build: `readable.opt_map()`, NOT a blanket -O1) and compares the assembly with the committed baseline asm
`work/obj/<ADDR>.s`.

  readable_try.py ADDR                    compile work/ADDR/candidate.c as it is now (sanity check; should be identical)
  readable_try.py ADDR v1.c v2.c ...      compile each full-file variant, print identical=True/False
  readable_try.py ADDR v1.c --diff        also print the asm diff (baseline '<' vs variant '>')

Variants are complete C files (copy candidate.c, change one spelling). Nothing in work/ is modified; output goes to a
scratch directory. This is a helper for finding a binary-neutral spelling; `readable.py verify` stays the real gate.
"""
import argparse
import difflib
import re
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
from tools import readable  # noqa: E402
from ps2tr import compiler  # noqa: E402


def norm(path: Path) -> list[str]:
    return [l for l in path.read_text().splitlines() if not re.match(r"\s*[.#]", l)]


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("addr")
    ap.add_argument("variants", nargs="*", help="full-file C variants (default: the current candidate.c)")
    ap.add_argument("--diff", action="store_true", help="print the asm diff for non-identical variants")
    args = ap.parse_args()

    addr = args.addr.upper().removeprefix("0X").zfill(8)
    a = int(addr, 16)
    base_s = ROOT / "work" / "obj" / f"{addr}.s"
    if not base_s.exists():
        print(f"no baseline asm at {base_s}")
        return 2
    base = norm(base_s)
    opt = readable.opt_map().get(a, "-O1")
    srcs = [Path(v) for v in args.variants] or [readable.cand(a)]
    bad = 0
    with tempfile.TemporaryDirectory(prefix="rtry_") as d:
        for i, src in enumerate(srcs):
            # name the scratch copy like the real file so -DPS2_SELF_<ADDR> and the object name match
            work = Path(d) / f"v{i}" / "candidate.c"
            work.parent.mkdir()
            work.write_text(src.read_text("utf-8", errors="surrogateescape"), "utf-8", errors="surrogateescape")
            ok, log = compiler.compile_c(work, work.parent / f"{addr}.o", opt,
                                         ["-DPS2_FULL_BUILD", f"-DPS2_SELF_{addr}"])
            if not ok:
                first = next((l for l in log.splitlines() if "error" in l.lower()), log.strip()[:160])
                print(f"{src.name:28s} opt={opt}  COMPILE FAIL: {first[:150]}")
                bad += 1
                continue
            got = norm(work.parent / f"{addr}.s")
            same = got == base
            print(f"{src.name:28s} opt={opt}  identical={same}")
            if not same:
                bad += 1
                if args.diff:
                    for l in difflib.unified_diff(base, got, "baseline", src.name, lineterm="", n=1):
                        print("    " + l)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
