# Test Suites & Harnesses (`tests/`)

The `tests/` directory provides both **100% offline** unit/integration verification (backed by the C++ R5900/VU0/IPU interpreter) and **live PCSX2 A/B gameplay sandbox tests**.

---

## 1. `tests/run_tests.py` — Offline Unit & Integration Runner

Discovers and runs all `tests/unit/test_*.py` and `tests/integration/test_*.py` suites without launching PCSX2.

```powershell
# Run ALL offline unit + integration tests
.venv/Scripts/python tests/run_tests.py

# Run only unit tests or only integration tests
.venv/Scripts/python tests/run_tests.py --suite unit
.venv/Scripts/python tests/run_tests.py --suite integration

# Filter by module name or test method glob pattern
.venv/Scripts/python tests/run_tests.py --module test_signatures
.venv/Scripts/python tests/run_tests.py --module test_vu0_vector_matrix
.venv/Scripts/python tests/run_tests.py --pattern "*memcpy*"

# Print per-function original instruction coverage and export JSON report
.venv/Scripts/python tests/run_tests.py --coverage-report --json work/test_report.json
```

### What Is Tested
- **`tests/unit/`:**
  - `test_signatures.py` — MIPS R5900 relocatable masking, synthetic relocated/mutated ELF matching, and all 5 export formats (no difftest samples required).
  - Subsystem oracle unit tests (`test_00100008_start.py`, `test_0013A6D0_car_chassis.py`, `test_0015ADB0_chase_camera.py`, `test_vu0_vector_matrix.py`, `test_deep_branch_coverage.py`, `test_all_sampled_c_functions.py`, `test_unsampled_*.py`, etc.) using `tests/oracle.py`.
- **`tests/integration/`:**
  - `test_abi_and_invariants.py` — Runs `tools/proto_lint.py`, `tools/audit/selfloop_scan.py`, `tools/audit/gp_ptr_audit.py`, and verifies documented `$v0` return contracts.
  - `test_call_trees.py` — Whole-C-build call-tree tests (`work/tree/img` vs original ELF).
  - `test_savestate_lockstep.py` — Full-RAM lockstep test against an extracted PCSX2 savestate (`work/_ss/c01_*`, auto-skipped if not present).
- **`tests/test_readable_gate.py`:** Standalone regression test verifying that `tools/readable.py verify` catches real code changes and accepts binary-neutral renames/comments.

---

## 2. `tests/oracle.py` — Writing New Offline Oracle Tests

Shared `OracleTestCase` base class used by `tests/unit/` and `tests/integration/`. Provides:
- `TestCase.from_sample(addr, sample_name)` — Load a recorded PCSX2 state from `work/difftest/<ADDR>/`.
- `self.assertOracleMatch(addr, tc, ...)` — Compile/cache the C function, run original vs C in `ps2tr/r5900_fast.dll`, track instruction coverage, and fail with an exact register/memory diff on any divergence.
- `self.assertTreeMatch(addr, tc, ...)` — Compare the whole compiled C tree (`work/tree/img`) against the original ELF.

---

## 3. `tests/sandbox/run_sandbox_tests.py` — Live PCSX2 A/B Sandbox Suite

Runs deterministic in-game scenarios inside PCSX2 using the Debug Sandbox Mod (`mods/debug_sandbox/`) on **both** the retail ELF (`work/SLUS_201.74.modded`) and the full C ELF (`work/SLUS_201.74.full.modded`), comparing telemetry and optionally generating side-by-side screenshots.

```powershell
# List all available sandbox tests
.venv/Scripts/python tests/sandbox/run_sandbox_tests.py --list

# Run all A/B sandbox tests with screenshots
.venv/Scripts/python tests/sandbox/run_sandbox_tests.py --shots

# Run a single category or specific tests (re-injecting debug_mod.c first)
.venv/Scripts/python tests/sandbox/run_sandbox_tests.py --reinject --category physics --shots
.venv/Scripts/python tests/sandbox/run_sandbox_tests.py --test physics_straight_accel,powerup_0_bad_gas_debuff --show

# Offline comparison of two previously saved run JSONs
.venv/Scripts/python tests/sandbox/run_sandbox_tests.py --compare work/sandbox_runs/latest/orig.json work/sandbox_runs/latest/full.json
```
Categories: `physics`, `stunts`, `powerups`, `props`, `ai`, `tracks_ui`.

---

## 4. Coverage & VU0 Helper Scripts

- **`tests/harvest_branch_vectors.py`**: Uses `difftest.py`'s C++ `FastContext` corpus-guided mutator to harvest deterministic branch-covering input vectors for `tests/unit/test_deep_branch_coverage.py`.
- **`tests/vu_exit_report.py`**: Runs VU0-using functions and reports VU0 register/flag exit invariants across recorded samples:
  ```powershell
  .venv/Scripts/python tests/vu_exit_report.py --all
  ```
