"""CLI Runner for the Rumble Racing Sandbox & Trainer A/B Test Suite.

Runs reproducible tests covering physics, ramps/stunts, all 12 power-ups,
ground hazard mines, props/eggs/bonuses, AI opponents, Trainer UI, and retail tracks
across BOTH original retail (`work/SLUS_201.74.modded`) and full-C (`work/SLUS_201.74.full.modded`).

Examples:
    # List all available tests & categories
    .\\.venv\\Scripts\\python tests/sandbox/run_sandbox_tests.py --list

    # Run full A/B suite (Original vs Full-C) with screenshots
    .\\.venv\\Scripts\\python tests/sandbox/run_sandbox_tests.py --shots

    # Run one category A/B (e.g. physics, stunts, powerups, props, ai, tracks_ui)
    .\\.venv\\Scripts\\python tests/sandbox/run_sandbox_tests.py --category powerups --shots

    # Run specific tests A/B with visible PCSX2 window
    .\\.venv\\Scripts\\python tests/sandbox/run_sandbox_tests.py --test physics_straight_accel,powerup_0_bad_gas_debuff --show

    # Run only on the Full-C modded build (no A/B)
    .\\.venv\\Scripts\\python tests/sandbox/run_sandbox_tests.py --elf full --category props

    # Re-inject mod into both ELFs before running
    .\\.venv\\Scripts\\python tests/sandbox/run_sandbox_tests.py --reinject --category physics

    # Offline re-compare two saved run JSONs
    .\\.venv\\Scripts\\python tests/sandbox/run_sandbox_tests.py --compare work/sandbox_runs/latest/orig.json work/sandbox_runs/latest/full.json
"""
from __future__ import annotations

import argparse
import datetime as dt_mod
import json
import sys
import time
import traceback
from pathlib import Path
from typing import Any

REPO_ROOT = Path(__file__).resolve().parents[2]
if str(REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(REPO_ROOT))

# Import all test modules so @register_test populates REGISTRY
from tests.sandbox import (  # noqa: E402, F401
    test_ai_multi,
    test_physics,
    test_powerups,
    test_props_hazards,
    test_ramps_stunts,
    test_tracks_ui,
)
from tests.sandbox.harness import (  # noqa: E402
    FULL_MODDED_ELF,
    ORIG_MODDED_ELF,
    REGISTRY,
    SandboxSession,
    SandboxTest,
    TestContext,
    compare_test_results,
    reinject_mods,
    write_ab_report,
)


def select_tests(categories: list[str] | None, names: list[str] | None) -> list[SandboxTest]:
    tests = list(REGISTRY)
    if categories:
        cats = {c.strip().lower() for c in categories}
        tests = [t for t in tests if t.category.lower() in cats]
    if names:
        wanted = {n.strip().lower() for n in names}
        tests = [t for t in tests if t.name.lower() in wanted]
    return tests


def run_suite_on_elf(
    elf_path: Path,
    label: str,
    tests: list[SandboxTest],
    out_dir: Path,
    show: bool = False,
    take_shots: bool = False,
) -> dict[str, dict[str, Any]]:
    print(f"\n=== Running {len(tests)} test(s) on [{label}] ({elf_path.name}) ===", flush=True)
    session = SandboxSession(elf_path, show=show)
    results: dict[str, dict[str, Any]] = {}
    t_suite = time.time()
    try:
        session.start()
        for idx, t in enumerate(tests, 1):
            t0 = time.time()
            ctx = TestContext(out_dir=out_dir / label, take_shots=take_shots, tag=t.name)
            print(f"  [{idx:2d}/{len(tests)}] {t.category:10s} | {t.name:36s} ... ", end="", flush=True)
            try:
                metrics = t.fn(session, ctx)
                elapsed = round(time.time() - t0, 2)
                results[t.name] = {
                    "name": t.name,
                    "category": t.category,
                    "elapsed_s": elapsed,
                    "metrics": metrics,
                    "shots": ctx.shots,
                    "error": None,
                }
                print(f"OK ({elapsed:.1f}s)  {metrics}", flush=True)
                if t.requires_reload_after and idx < len(tests):
                    session._in_sandbox_arena = False  # force clean reload before next test
            except Exception as exc:
                elapsed = round(time.time() - t0, 2)
                err_str = f"{type(exc).__name__}: {exc}"
                results[t.name] = {
                    "name": t.name,
                    "category": t.category,
                    "elapsed_s": elapsed,
                    "metrics": {},
                    "shots": ctx.shots,
                    "error": err_str,
                    "traceback": traceback.format_exc(),
                }
                print(f"ERROR ({elapsed:.1f}s): {err_str}", flush=True)
                # Try recovering the session if PCSX2 died or froze
                try:
                    session.close()
                    if idx < len(tests):
                        session.start()
                except Exception as rec_exc:
                    print(f"  FATAL: could not restart PCSX2 session: {rec_exc}", flush=True)
                    break
    finally:
        session.close()

    out_dir.mkdir(parents=True, exist_ok=True)
    run_json = out_dir / f"{label}.json"
    run_json.write_text(json.dumps({"label": label, "elf": str(elf_path), "elapsed_s": round(time.time() - t_suite, 1), "results": results}, indent=2))
    print(f"Saved [{label}] run -> {run_json} ({time.time() - t_suite:.1f}s total)", flush=True)
    return results


def print_list() -> None:
    by_cat: dict[str, list[SandboxTest]] = {}
    for t in REGISTRY:
        by_cat.setdefault(t.category, []).append(t)
    print(f"Registered Sandbox Tests ({len(REGISTRY)} total across {len(by_cat)} categories):\n")
    for cat, items in by_cat.items():
        print(f"[{cat}] ({len(items)} tests)")
        for t in items:
            print(f"  - {t.name:38s}  {t.description}")
        print()


def main() -> int:
    ap = argparse.ArgumentParser(description="Rumble Racing Sandbox & Trainer A/B Test Suite")
    ap.add_argument("--list", action="store_true", help="List all tests and exit")
    ap.add_argument("--category", help="Comma-separated categories (physics,stunts,powerups,props,ai,tracks_ui)")
    ap.add_argument("--test", help="Comma-separated specific test names")
    ap.add_argument("--elf", help="Single run target: 'orig', 'full', or path to an ELF (default: A/B orig vs full)")
    ap.add_argument("--orig-elf", type=Path, default=ORIG_MODDED_ELF)
    ap.add_argument("--full-elf", type=Path, default=FULL_MODDED_ELF)
    ap.add_argument("--reinject", action="store_true", help="Re-run inject_mod.py on both ELFs before testing")
    ap.add_argument("--show", action="store_true", help="Show PCSX2 window instead of headless/hidden")
    ap.add_argument("--shots", action="store_true", help="Capture screenshots for each test & build A/B side-by-sides")
    ap.add_argument("--out", type=Path, help="Output directory (default: work/sandbox_runs/<timestamp>)")
    ap.add_argument("--compare", nargs=2, metavar=("ORIG_JSON", "FULL_JSON"), help="Offline compare two saved run JSONs")
    args = ap.parse_args()

    if args.list:
        print_list()
        return 0

    cats = args.category.split(",") if args.category else None
    names = args.test.split(",") if args.test else None
    tests = select_tests(cats, names)
    if not tests:
        print("No tests matched your filter. Run with --list to see available tests.", file=sys.stderr)
        return 2

    if args.compare:
        ja = json.loads(Path(args.compare[0]).read_text())
        jb = json.loads(Path(args.compare[1]).read_text())
        out_dir = args.out or Path(args.compare[0]).parent
        t_by_name = {t.name: t for t in REGISTRY}
        comps = []
        for t in tests:
            # A test missing from either saved run (e.g. the run aborted early) is an ERROR, exactly like the
            # live A/B path below, never silently dropped.
            comps.append(compare_test_results(
                t_by_name[t.name],
                ja["results"].get(t.name, {"error": "missing from first --compare file"}),
                jb["results"].get(t.name, {"error": "missing from second --compare file"}),
                diff_dir=out_dir / "ab_shots"))
        md = write_ab_report(out_dir, comps, {"orig_elf": ja.get("elf"), "full_elf": jb.get("elf")})
        print(md.read_text())
        return 0 if all(c["status"] == "PASS" for c in comps) else 1

    if args.reinject:
        print("Re-injecting Debug Sandbox Mod into both ELFs...", flush=True)
        reinject_mods()

    stamp = dt_mod.datetime.now().strftime("%Y%m%d_%H%M%S")
    out_dir = args.out or (REPO_ROOT / "work" / "sandbox_runs" / stamp)

    if args.elf:
        if args.elf == "orig":
            elf_p, lbl = args.orig_elf, "orig"
        elif args.elf == "full":
            elf_p, lbl = args.full_elf, "full"
        else:
            elf_p, lbl = Path(args.elf), Path(args.elf).stem
        res = run_suite_on_elf(elf_p, lbl, tests, out_dir, show=args.show, take_shots=args.shots)
        errs = sum(1 for r in res.values() if r.get("error"))
        return 0 if errs == 0 else 1

    # Default: full A/B comparison (Original Modded vs Full-C Modded)
    res_orig = run_suite_on_elf(args.orig_elf, "orig", tests, out_dir, show=args.show, take_shots=args.shots)
    res_full = run_suite_on_elf(args.full_elf, "full", tests, out_dir, show=args.show, take_shots=args.shots)

    comps = [
        compare_test_results(
            t,
            res_orig.get(t.name, {"error": "missing"}),
            res_full.get(t.name, {"error": "missing"}),
            diff_dir=(out_dir / "ab_shots") if args.shots else None,
        )
        for t in tests
    ]
    md = write_ab_report(out_dir, comps, {"orig_elf": str(args.orig_elf), "full_elf": str(args.full_elf)})
    print("\n" + "=" * 78)
    print(md.read_text())
    print(f"Report written to: {md}")
    return 0 if all(c["status"] == "PASS" for c in comps) else 1


if __name__ == "__main__":
    raise SystemExit(main())
