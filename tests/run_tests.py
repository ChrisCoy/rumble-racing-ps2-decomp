"""Unified runner for Rumble Racing (SLUS_201.74) unit & integration tests.

Usage:
  .\\.venv\\Scripts\\python tests/run_tests.py                         # run ALL unit + integration tests
  .\\.venv\\Scripts\\python tests/run_tests.py --suite unit            # unit tests only
  .\\.venv\\Scripts\\python tests/run_tests.py --suite integration     # integration tests only
  .\\.venv\\Scripts\\python tests/run_tests.py --module test_vu0_vector_matrix
  .\\.venv\\Scripts\\python tests/run_tests.py --pattern "*memcpy*"
  .\\.venv\\Scripts\\python tests/run_tests.py --coverage-report       # print per-function insn coverage
  .\\.venv\\Scripts\\python tests/run_tests.py --json work/test_report.json
"""
from __future__ import annotations

import argparse
import fnmatch
import json
import sys
import time
import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[1]
if str(REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(REPO_ROOT))

from tests import oracle  # noqa: E402


def _iter_tests(suite: unittest.TestSuite):
    for item in suite:
        if isinstance(item, unittest.TestSuite):
            yield from _iter_tests(item)
        else:
            yield item


def discover_suite(suite_kind: str, module_filter: str | None, pattern: str | None) -> unittest.TestSuite:
    loader = unittest.TestLoader()
    roots: list[Path] = []
    if suite_kind in ("all", "unit"):
        roots.append(REPO_ROOT / "tests" / "unit")
    if suite_kind in ("all", "integration"):
        roots.append(REPO_ROOT / "tests" / "integration")

    combined = unittest.TestSuite()
    for r in roots:
        if not r.exists():
            continue
        pat = f"{module_filter}.py" if module_filter else "test_*.py"
        if module_filter and not module_filter.startswith("test_"):
            pat = f"*{module_filter}*.py"
        sub = loader.discover(str(r), pattern=pat, top_level_dir=str(REPO_ROOT))
        for t in _iter_tests(sub):
            tid = t.id()
            if pattern and not fnmatch.fnmatch(tid.lower(), f"*{pattern.lower()}*"):
                continue
            combined.addTest(t)
    return combined


def collect_coverage(*, verbose: bool = False) -> dict:
    from ps2tr import binary
    funcs = binary.functions()
    rows = []
    tot_cov = 0
    tot_insns = 0
    for addr in sorted(oracle.COVERAGE_TRACKER):
        fn = funcs.get(int(addr, 16))
        if not fn:
            continue
        n_insns = (fn.end - fn.start) // 4
        n_cov = len(oracle.COVERAGE_TRACKER[addr])
        cases = oracle.CASE_COUNTER.get(addr, 0)
        pct = 100.0 * n_cov / n_insns if n_insns else 100.0
        tot_cov += n_cov
        tot_insns += n_insns
        rows.append((addr, fn.name, cases, n_cov, n_insns, pct))
    if verbose:
        print("\n=== Original Instruction Coverage by Tested Function ===")
        print(f"{'ADDR':8s} {'NAME':26s} {'CASES':>5s} {'INSNS':>11s} {'COV':>7s}")
        for addr, name, cases, n_cov, n_insns, pct in rows:
            print(f"{addr:8s} {name:26s} {cases:5d} {n_cov:5d}/{n_insns:<5d} {pct:6.1f}%")
    if tot_insns:
        print(f"\nTotal covered across {len(rows)} tested functions: {tot_cov}/{tot_insns} insns ({100.0*tot_cov/tot_insns:.1f}%), {sum(oracle.CASE_COUNTER.values())} oracle executions")
    return {r[0]: {"name": r[1], "cases": r[2], "covered": r[3], "total": r[4], "pct": round(r[5], 2)} for r in rows}


def main() -> int:
    ap = argparse.ArgumentParser(description="Rumble Racing offline unit & integration test runner")
    ap.add_argument("--suite", choices=("all", "unit", "integration"), default="all")
    ap.add_argument("--module", default=None, help="Filter test module name (substring or exact)")
    ap.add_argument("--pattern", default=None, help="Filter test method id (substring/glob)")
    ap.add_argument("--failfast", action="store_true")
    ap.add_argument("--quiet", action="store_true")
    ap.add_argument("--coverage-report", action="store_true")
    ap.add_argument("--json", default=None, help="Write JSON summary report to this path")
    args = ap.parse_args()

    suite = discover_suite(args.suite, args.module, args.pattern)
    n_tests = suite.countTestCases()
    print(f"Discovered {n_tests} test(s) [suite={args.suite}]", flush=True)
    if n_tests == 0:
        return 1

    t0 = time.time()
    runner = unittest.TextTestRunner(verbosity=1 if args.quiet else 2, failfast=args.failfast)
    result = runner.run(suite)
    elapsed = time.time() - t0

    cov_data = None
    if args.coverage_report or args.json:
        cov_data = collect_coverage(verbose=args.coverage_report)

    print(
        f"\nSummary: ran={result.testsRun} passed={result.testsRun - len(result.failures) - len(result.errors) - len(result.skipped)} "
        f"failed={len(result.failures)} errors={len(result.errors)} skipped={len(result.skipped)} "
        f"oracle_cases={sum(oracle.CASE_COUNTER.values())} funcs_tested={len(oracle.COVERAGE_TRACKER)} "
        f"time={elapsed:.2f}s",
        flush=True,
    )

    if args.json:
        out = {
            "ran": result.testsRun,
            "failures": [(t.id(), tb) for t, tb in result.failures],
            "errors": [(t.id(), tb) for t, tb in result.errors],
            "skipped": [(t.id(), reason) for t, reason in result.skipped],
            "oracle_cases": sum(oracle.CASE_COUNTER.values()),
            "funcs_tested": len(oracle.COVERAGE_TRACKER),
            "elapsed_s": round(elapsed, 3),
            "coverage": cov_data,
        }
        Path(args.json).write_text(json.dumps(out, indent=2), encoding="utf-8")

    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    sys.exit(main())
