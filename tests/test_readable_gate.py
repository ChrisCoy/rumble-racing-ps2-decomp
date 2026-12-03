"""Gate self-test for readable.py (run: .venv/Scripts/python tests/test_readable_gate.py).

Needs the baseline (`readable.py baseline`). Uses one small function and restores every byte it touches:
  1. a readability-only edit (comment + local rename) PASSES the gate;
  2. a code-changing edit FAILS the gate;
  3. a rename whose gate fails is rolled back (sources and maps byte-identical to before);
  4. names that collide with existing identifiers / address names / keywords are refused.
"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT))

from tools import readable  # noqa: E402
from ps2tr import names  # noqa: E402


def small_target() -> int:
    """Smallest plain-C function with a real body, no inline asm, and an integer constant in the body to mutate.
    (Doc comments added by the readability phase can push empty stubs into the line window, so a body check is needed.)"""
    import re
    info = readable.scan_all()

    def has_constant(a: int) -> bool:
        text = readable.read_text(readable.cand(a))
        return "{" in text and re.search(r"(?<![\w.])(\d+)(?![\w.])", text[text.index("{"):]) is not None

    pool = sorted((i["lines"], a) for a, i in info.items() if not i["naked"] and 12 < i["lines"] < 40
                  and "__asm__" not in readable.read_text(readable.cand(a)) and has_constant(a))
    return pool[0][1]


def main() -> int:
    addr = small_target()
    p = readable.cand(addr)
    orig = p.read_bytes()
    fmap, dmap = readable.FMAP.read_bytes(), (names.DATA_MAP.read_bytes() if names.DATA_MAP.exists() else None)
    fails = 0

    def check(cond: bool, what: str) -> None:
        nonlocal fails
        print(("ok   " if cond else "FAIL ") + what)
        fails += 0 if cond else 1

    try:
        # 1. comment-only edit passes
        p.write_bytes(b"/* gate self-test: comment only */\n" + orig)
        passed, failed = readable.verify_addrs([addr], quiet=True)
        check(passed == [addr] and not failed, f"{readable.A(addr)}: comment-only edit passes")

        # 2. code edit fails (flip the first integer constant that appears in the body)
        text = orig.decode("utf-8", errors="surrogateescape")
        import re
        m = re.search(r"(?<![\w.])(\d+)(?![\w.])", text[text.index("{"):])
        assert m, "no integer constant to mutate"
        k = text.index("{") + m.start(1)
        p.write_bytes((text[:k] + str(int(m.group(1)) + 1) + text[k + len(m.group(1)):]).encode("utf-8", errors="surrogateescape"))
        passed, failed = readable.verify_addrs([addr], quiet=True)
        check(failed == [addr], f"{readable.A(addr)}: changing a constant fails the gate")
        p.write_bytes(orig)

        # 3. rollback: force the gate to fail and compare bytes
        real_verify = readable.verify_addrs
        readable.verify_addrs = lambda addrs, accept=False, quiet=False: ([], list(addrs))
        before = {readable.cand(a): readable.cand(a).read_bytes() for a in readable.all_addrs()}
        rc = readable.apply_renames([{"target": f"func_{readable.A(addr)}", "name": "gate_selftest_probe", "confidence": "guess",
                                      "module": "", "note": ""}], verify=True)
        readable.verify_addrs = real_verify
        same = all(readable.cand(a).read_bytes() == b for a, b in ((int(c.parent.name, 16), b) for c, b in before.items()))
        check(rc == 1 and same and readable.FMAP.read_bytes() == fmap, "failed gate restores sources and map byte-for-byte")

        # 4. validation
        idents = {"i", "count"}
        for bad, why in (("int", "keyword"), ("func_00100008", "address name"), ("count", "existing identifier"), ("a b", "bad chars")):
            check(readable.validate_name(bad, set(), idents) is not None, f"refuses {bad!r} ({why})")
        check(readable.validate_name("race_update_car", set(), idents) is None, "accepts a fresh descriptive name")
    finally:
        p.write_bytes(orig)
        readable.FMAP.write_bytes(fmap)
        if dmap is None:
            names.DATA_MAP.unlink(missing_ok=True)
        else:
            names.DATA_MAP.write_bytes(dmap)
        names._load.cache_clear()
    print("self-test:", "PASS" if not fails else f"{fails} failure(s)")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
