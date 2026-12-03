"""Find non-accepted candidates that break boot, by delta debugging over PCSX2 boot checks.

Oracle (boot_ok): build accepted + <subset> with build_full_elf.py --accepted-only --include, boot it with the
disc, and require the EE to idle in VSync (original 0x00109820 or its C translation) like the original game does
at the memory-card prompt. Anything else (VSync2 loop, crash, exception) is a failure.

    python bisect_boot.py                 # candidates = all non-accepted functions
    python bisect_boot.py --pool 00100A18,00109860,...
Results are appended to work/bisect_boot.log; culprits are listed at the end.
"""
import argparse
import json
import re
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from ps2tr import names

PY = sys.executable
BASE: list[str] = []  # frozen accepted set at start (agents may accept more while we run)
LOG = ROOT / "work" / "bisect_boot.log"
OK_RE = re.compile(r"\[(C:func_00109820|entry_00109830|VSync)\+")


def log(msg: str) -> None:
    line = f"{time.strftime('%H:%M:%S')} {msg}"
    print(line, flush=True)
    with open(LOG, "a", encoding="utf-8") as f:
        f.write(line + "\n")


SWAP: list[str] = []  # --swap mode: subset selects which functions use work/K/<swap_new> instead of <swap_old>
SWAP_FILES = ("candidate.agent_synced.c", "candidate.pre_agent.c")


def image_diff(ref: Path, img: Path) -> float:
    try:
        from PIL import Image, ImageChops, ImageStat
        A = Image.open(ref).convert("RGB")
        B = Image.open(img).convert("RGB").resize(A.size)
        box = (380, 45, A.size[0] - 10, A.size[1] - 10)  # game area of the PCSX2 -nogui window
        A, B = A.crop(box).resize((320, 224)), B.crop(box).resize((320, 224))
        return sum(ImageStat.Stat(ImageChops.difference(A, B)).mean) / 3
    except Exception:
        return 999.0


def boot_ok(subset: list[str], seconds: int) -> bool:
    sel = ROOT / "work" / "bisect_set.txt"
    if SWAP:
        import shutil
        for k in SWAP:
            shutil.copy(ROOT / "work" / k / (SWAP_FILES[0] if k in subset else SWAP_FILES[1]), names.source_path(k))
        subset_for_set = []
    else:
        subset_for_set = subset
    sel.write_text(",".join(sorted(set(BASE + subset_for_set))))
    b = subprocess.run([PY, str(ROOT / "tools" / "build_full_elf.py"), "--only-file", str(sel), "--output", "SLUS_201.74.bisect"],
                       cwd=ROOT, capture_output=True, text=True)
    if b.returncode != 0 or "Full ELF written" not in b.stdout:
        log(f"BUILD FAILED for subset of {len(subset)}: {b.stdout[-400:]} {b.stderr[-400:]}")
        return False
    r = subprocess.run([PY, "boot_check.py", "work/SLUS_201.74.bisect", "--seconds", str(seconds), "--stack-words", "0", "--linked", "work/obj/_linked.elf",
                        "--shot", str(ROOT / "work" / "bisect_last.png")],
                       cwd=ROOT, capture_output=True, text=True, timeout=seconds + 150)
    samples = [l for l in r.stdout.splitlines() if " pc=" in l]
    lit_m = re.search(r"lit=([0-9.]+)", r.stdout)
    lit = float(lit_m.group(1)) if lit_m else 0.0
    # Visual oracle: the original shows the memory-card prompt (lit ~0.54); a black screen is ~0.0.
    d = image_diff(ROOT / "work" / "ref_accepted.png", ROOT / "work" / "bisect_last.png")
    # Visual oracle: mean abs pixel diff vs a reference capture of a correct boot (two correct boots: ~0.2).
    ok = len(samples) >= 2 and all(OK_RE.search(l) for l in samples[-2:]) and lit >= 0.2 and d <= 3.0
    lit = f"{lit} diff={d:.2f}"
    log(f"{'PASS' if ok else 'FAIL'} n={len(subset)} lit={lit} last={samples[-1].strip() if samples else r.stdout[-200:]!r}")
    return ok


def find_culprits(pool: list[str], base: list[str], seconds: int) -> list[str]:
    """Return functions from pool that, added to base, break boot (repeated binary search).

    Invariant: base + good + lo FAILS while base + good PASSES. When the first half passes it is kept in `good`
    (dropping it would lose interactions and blame an innocent function). Stops when no single function
    can be blamed (a failure that only appears from many small contributions)."""
    culprits: list[str] = []
    remaining = list(pool)
    while remaining:
        if boot_ok(base + remaining, seconds):
            break
        good: list[str] = []
        lo = remaining
        while len(lo) > 1:
            half, rest = lo[: len(lo) // 2], lo[len(lo) // 2:]
            if boot_ok(base + good + half, seconds):
                good, lo = good + half, rest
            else:
                lo = half
        culprit = lo[0]
        if boot_ok(base + good + [culprit], seconds):  # flaky/cumulative: nothing fails on its own
            log(f"=== NO SINGLE CULPRIT (cumulative or flaky failure; last candidate {culprit}); stopping")
            break
        log(f"CULPRIT {culprit} (with {len(good)} good functions)")
        culprits.append(culprit)
        remaining = [a for a in remaining if a != culprit]
    return culprits


def verify_each(pool: list[str], seconds: int) -> list[str]:
    """Boot base + each function alone; return those that fail."""
    bad = []
    for a in pool:
        if not boot_ok([a], seconds):
            log(f"VERIFIED BAD {a}")
            bad.append(a)
        else:
            log(f"verified ok {a}")
    return bad


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--pool", default="", help="comma-separated addresses (default: every non-accepted function)")
    ap.add_argument("--seconds", type=int, default=24)
    ap.add_argument("--swap", action="store_true", help="pool functions are all built; subset picks new (agent_synced) vs old (pre_agent) source")
    ap.add_argument("--exclude", default="", help="comma-separated addresses never translated (kept original MIPS)")
    ap.add_argument("--base-file", help="file with the comma-separated base set")
    ap.add_argument("--verify", action="store_true", help="test each pool function alone against the base")
    ap.add_argument("--base-all", action="store_true", help="base = every function with a candidate.c except the pool")
    a = ap.parse_args()
    st = json.loads((ROOT / "memory" / "state.json").read_text())["functions"]
    pool = [x.strip().upper() for x in a.pool.split(",") if x.strip()] or sorted(
        k for k, v in st.items() if v.get("status") != "accepted" and names.source_path(k).exists())
    excl = {x.strip().upper() for x in a.exclude.split(",") if x.strip()}
    if a.base_file:
        BASE.extend(x.strip().upper() for x in Path(a.base_file).read_text().split(",") if x.strip())
    elif a.swap:
        SWAP.extend(pool)
        BASE.extend(sorted(k for k in st if k not in excl and names.source_path(k).exists()))
    elif a.base_all:
        BASE.extend(sorted(k for k in st if k not in pool and k not in excl and names.source_path(k).exists()))
    else:
        BASE.extend(sorted(k for k, v in st.items() if v.get("status") == "accepted"))
    log(f"=== bisect start: base={len(BASE)}: pool={len(pool)}")
    if not boot_ok([], a.seconds):
        log("=== BASE ALONE FAILS: bisecting the pool is meaningless; fix the base first")
        return 1
    if a.verify:
        bad = verify_each(pool, a.seconds)
        log(f"=== verified bad: {','.join(bad) or 'none'}")
        return 0
    culprits = find_culprits(pool, [], a.seconds)
    log(f"=== culprits: {','.join(culprits) or 'none'}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
