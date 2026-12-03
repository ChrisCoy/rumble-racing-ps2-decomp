# Tools Overview & LLM Operating Guide

This document is the master index of every CLI tool, static auditor, test runner, and library module in this repository. It is written specifically so an **AI agent / LLM** (or human contributor) can immediately choose the right tool, know its exact flags and prerequisites, and then open the dedicated guide in `docs/tools/` for deep usage details.

### Dedicated Tool Guides (`docs/tools/`)
| Guide | Tools Covered |
|---|---|
| [docs/tools/r5900-interpreter.md](tools/r5900-interpreter.md) | **PS2 EE R5900 / VU0 / IPU Interpreter** (`ps2tr/r5900.py`, `vu0.py`, `ipu.py`, `r5900_fast.cpp`, `ipu_native.h`) |
| [docs/tools/build-and-iso.md](tools/build-and-iso.md) | `tools/build_full_elf.py`, `tools/build_iso.py`, `mods/debug_sandbox/inject_mod.py` |
| [docs/tools/difftest-and-crosscheck.md](tools/difftest-and-crosscheck.md) | `tools/difftest.py` (`replay`, `vary`, `tree --bisect`, `record`), `tools/crosscheck.py` |
| [docs/tools/readability.md](tools/readability.md) | `tools/readable.py`, `tools/readable_try.py` |
| [docs/tools/static-audits.md](tools/static-audits.md) | `tools/proto_lint.py`, `tools/sigscan.py`, `tools/audit/*` |
| [docs/tools/sigmatch.md](tools/sigmatch.md) | `tools/sigmatch.py`, `ps2tr/signatures.py` |
| [docs/tools/pcsx2-automation.md](tools/pcsx2-automation.md) | `tools/campaign.py`, `tools/drive.py`, `tools/boot_check.py`, `tools/bisect_boot.py` |
| [docs/tools/translation-agent.md](tools/translation-agent.md) | `tools/agent.py`, `tools/ghidra/export_decomp.ps1`, `tools/prompts/translate.md` |
| [docs/tools/test-suites.md](tools/test-suites.md) | `tests/run_tests.py`, `tests/sandbox/run_sandbox_tests.py`, `tests/oracle.py`, `tests/harvest_branch_vectors.py`, `tests/vu_exit_report.py` |
| [docs/tools/debug-sandbox-mod.md](tools/debug-sandbox-mod.md) | **Debug Sandbox Arena & Trainer Mod** (`mods/debug_sandbox/debug_mod.c`, `inject_mod.py`, `sandbox_map.h`) |

---

## 0. Global Rules for Running Tools

- **Working directory:** Always run commands from the **repository root**.
- **Python interpreter:** Always invoke `.venv/Scripts/python` (Windows) or `.venv/bin/python` (Linux/macOS), never a bare global `python`.
- **Configuration:** Tools read paths (retail ELF, `ps2dev` GCC, optional PCSX2/disc) from `config.toml` (copied from `config.example.toml`).
- **Generated outputs:** All temporary build artifacts, ELFs, ISOs, and difftest snapshots live under `work/` (gitignored).
- **Readable symbol mapping:** Source files in `src/` use human-readable names mapped by `symbols/function_map.csv` and `symbols/data_map.csv`. `ps2tr/compiler.py` transparently maps readable names back to `func_XXXXXXXX` / `D_XXXXXXXX` before GCC. Any custom script scanning C source for address symbols must read files via `ps2tr.names.read_canonical(path)`.

---

## 1. Quick Decision Matrix ("Which Tool Do I Need?")

| Goal / Situation | Tool & Command | Needs PCSX2? |
|---|---|---|
| Compile all 2,172 C functions into a bootable PS2 ELF | `tools/build_full_elf.py` | No |
| Package compiled ELF into a standalone bootable PS2 ISO | `tools/build_iso.py` | No (needs retail `.bin`) |
| Verify a readability edit did **not** change a single compiled byte | `tools/readable.py verify --changed` (or `ADDR`) | No |
| Test alternative C spellings against baseline asm quickly | `tools/readable_try.py ADDR v1.c --diff` | No |
| Rename a function (`func_X`) or global (`D_X`) across the codebase | `tools/readable.py rename TARGET NAME` | No |
| Prove a single C function matches original MIPS on recorded states | `tools/difftest.py replay ADDR` | No |
| Fuzz/mutate inputs to hit uncovered branches of a function | `tools/difftest.py vary ADDR` | No |
| Debug a full-build bug when every function passes `replay` alone | `tools/difftest.py tree CALLER --bisect` | No |
| Verify C++ fast interpreter matches pure-Python reference | `tools/crosscheck.py --n 20` | No |
| Check for prototype/EABI, `b .` loop, `$gp` array, struct offset bugs | `tests/run_tests.py --module test_abi_and_invariants` | No |
| Run the full offline unit + integration test suite | `tests/run_tests.py` | No |
| Port `function_map.csv` / `data_map.csv` to PAL or another PS2 game | `tools/sigmatch.py match <target.elf>` | No |
| Record new machine-state samples from live gameplay | `tools/campaign.py` or `tools/difftest.py record ADDR` | **Yes** |
| Check if a rebuilt ELF boots cleanly in PCSX2 | `tools/boot_check.py work/SLUS_201.74.full` | **Yes** |
| Binary-search which C function(s) break boot in PCSX2 | `tools/bisect_boot.py` | **Yes** |
| Run A/B in-game physics/powerup/AI sandbox tests (orig vs C) | `tests/sandbox/run_sandbox_tests.py` | **Yes** |
| Run the PS2 → C translation loop on a new game/function | `tools/agent.py init` / `next` / `check` / `loop` | Optional |

---

## 2. Building & Packaging
> Deep dive: [docs/tools/build-and-iso.md](tools/build-and-iso.md)

### `tools/build_full_elf.py`
Compiles all `src/**/*.c` files using per-function optimization levels from `symbols/opt_levels.json`, links them at `0x00250000+` with GNU `ld`, writes 8-byte jump trampolines at the original entry points (`0x00100008..0x001D7BB8`), patches `_sbrk`/`SetupHeap` past the new segment, and emits `work/SLUS_201.74.full` with `SHF_ALLOC` section headers required by PCSX2.

```powershell
.venv/Scripts/python tools/build_full_elf.py
.venv/Scripts/python tools/build_full_elf.py --output SLUS_201.74.test
.venv/Scripts/python tools/build_full_elf.py --only-file subset.txt
.venv/Scripts/python tools/build_full_elf.py --base 0x0A000000 --image-only work/tree/img
```
- **Key flags:** `--only-file` (translate only listed addresses), `--accepted-only --include ADDR,...`, `--base` + `--image-only PATH` (relocated interpreter image for `difftest.py tree`).
- **Outputs:** `work/obj/*.o`, `work/obj/_linked.elf`, `work/SLUS_201.74.full`.

### `tools/build_iso.py`
Injects `work/SLUS_201.74.full` into a copy of the retail Mode2/Form1 CD image (`config.toml [pcsx2].disc`), keeping all game assets at their original LBAs, patching ISO-9660 PVD + `SLUS_201.74;1` entry, and verifying SHA-256 readback.

```powershell
.venv/Scripts/python tools/build_iso.py
.venv/Scripts/python tools/build_iso.py --no-build --elf work/SLUS_201.74.full --output work/RumbleRacing_recomp.iso
```

### `mods/debug_sandbox/inject_mod.py`
Standalone post-build overlay injector that compiles `mods/debug_sandbox/debug_mod.c` to high EE RAM (`0x01F40000`) and patches JAL hook sites into either the retail ELF or `work/SLUS_201.74.full`.

```powershell
.venv/Scripts/python mods/debug_sandbox/inject_mod.py
.venv/Scripts/python mods/debug_sandbox/inject_mod.py --input work/SLUS_201.74.full --output work/SLUS_201.74.full.modded
```

---

## 3. Offline Differential Testing (The Oracle)
> Deep dive: [docs/tools/difftest-and-crosscheck.md](tools/difftest-and-crosscheck.md)

### `tools/difftest.py`
Bit-exact R5900 + VU0 + IPU/DMA differential tester comparing compiled C against the original retail R5900 machine code. Uses the fast C++ backend (`ps2tr/r5900_fast.cpp`, auto-compiled to `ps2tr/r5900_fast.dll`) by default; set `PS2TR_PY_ONLY=1` for pure Python or `PS2TR_IPU_PY=1` for Python IPU.

```powershell
# Single-function replay against recorded samples (callees = original MIPS)
.venv/Scripts/python tools/difftest.py replay 0012B190 --show 20
.venv/Scripts/python tools/difftest.py replayall --jobs 4 --changed

# Coverage-guided input mutation (catches bugs on unrecorded branches)
.venv/Scripts/python tools/difftest.py vary 0012B190
.venv/Scripts/python tools/difftest.py vary 0012B190 --focus s000:c012 --show 20
.venv/Scripts/python tools/difftest.py varyall --jobs 4 --changed

# Whole-C call tree (C calling C) + automatic culprit bisection
.venv/Scripts/python tools/difftest.py tree 001CB1B0 --bisect

# Inspect available recorded samples / record new ones from live PCSX2
.venv/Scripts/python tools/difftest.py status
.venv/Scripts/python tools/difftest.py record 0012B190,0012B3A0 --samples 5 --seconds 60
```
- **When to use:** Always after fixing behavior in a C function (`replay` + `vary`), and whenever the full ELF misbehaves despite per-function `MATCH` (`tree --bisect`).

### `tools/crosscheck.py`
Safety net for the oracle itself: runs identical `difftest.py` commands on both the C++ fast backend and the pure-Python reference interpreter (`ps2tr/r5900.py`, `vu0.py`, `ipu.py`) and requires byte-identical outputs.

```powershell
.venv/Scripts/python tools/crosscheck.py --n 20 --jobs 4
.venv/Scripts/python tools/crosscheck.py --funcs 00104188,00107870 --ref ipu_py
```
- **When to use:** Whenever modifying `ps2tr/r5900*.py`, `ps2tr/r5900_fast.cpp`, `ps2tr/vu0.py`, `ps2tr/ipu.py`, or `ps2tr/ipu_native.h`.

---

## 4. Readability & Binary-Neutral Refactoring
> Deep dive: [docs/tools/readability.md](tools/readability.md)

### `tools/readable.py`
Manages `symbols/function_map.csv`, `symbols/data_map.csv`, and the binary-neutral verification gate (`symbols/readability_baseline.json`). Every edit during readability work must pass `verify`, proving the compiled object hash (sections, relocations, globals) is **100% unchanged**.

```powershell
# Verification gate
.venv/Scripts/python tools/readable.py verify 00100008
.venv/Scripts/python tools/readable.py verify --changed
.venv/Scripts/python tools/readable.py verify --all --full

# Discovery & inspection (use `brief` instead of looping over `show`)
.venv/Scripts/python tools/readable.py status
.venv/Scripts/python tools/readable.py next 10 --module physics --order ready
.venv/Scripts/python tools/readable.py brief 0013A090 0013A6D0 --lines 120
.venv/Scripts/python tools/readable.py callers 0013A090
.venv/Scripts/python tools/readable.py callees 0013A090
.venv/Scripts/python tools/readable.py globals 30
.venv/Scripts/python tools/readable.py clusters 10

# Renaming & metadata
.venv/Scripts/python tools/readable.py rename 0013A090 car_apply_wheel_limits --confidence likely --module car
.venv/Scripts/python tools/readable.py rename D_001F1234 g_race_state
.venv/Scripts/python tools/readable.py rename-batch batch.csv
.venv/Scripts/python tools/readable.py check
.venv/Scripts/python tools/readable.py foreign
.venv/Scripts/python tools/readable.py baseline --force   # ONLY after intentional behavior fixes
```

### `tools/readable_try.py`
Fast sandbox for testing alternative C spellings (e.g. struct overlays vs pointer arithmetic) against the baseline assembly without touching repo files.

```powershell
.venv/Scripts/python tools/readable_try.py 0013A090 variant1.c variant2.c --diff
```

---

## 5. Static ABI & Invariant Auditors
> Deep dive: [docs/tools/static-audits.md](tools/static-audits.md)

All four core checks are also run automatically by `tests/integration/test_abi_and_invariants.py`.

| Tool | What it catches | Usage |
|---|---|---|
| `tools/proto_lint.py` | Caller `extern` prototype int/float arg count or return-kind mismatches vs callee definition (R5900 EABI passes ints in `$a0-$a3,$t0-$t3` and floats in `$f12-$f19` independently). | `.venv/Scripts/python tools/proto_lint.py [--quiet] [--json]` |
| `tools/sigscan.py` | Liveness analysis of original R5900 machine code to recover true `(n_int_args, n_float_args)` and flag C definitions/prototypes declaring too few args. | `.venv/Scripts/python tools/sigscan.py` |
| `tools/audit/selfloop_scan.py` | Scans compiled `work/obj/*.o` for accidental hoisted infinite busy-waits (`b . ; nop`) caused by missing `volatile` on polling globals. | `.venv/Scripts/python tools/audit/selfloop_scan.py [work/obj]` |
| `tools/audit/gp_ptr_audit.py` | Flags `$gp`-relative globals declared as arrays (`extern T D_0000XXXX[]`) when original asm loads a pointer (`lw r, off($gp)`), and vice-versa. | `.venv/Scripts/python tools/audit/gp_ptr_audit.py [ADDR...]` |
| `tools/audit/struct_comment_audit.py` | Compiles `_Static_assert(offsetof(...))` checks for every struct field with a `/* +0xNN */` offset comment using `ps2dev` GCC `-fsyntax-only`. | `.venv/Scripts/python tools/audit/struct_comment_audit.py [ADDR...] [--rel]` |
| `tools/audit/audit_callsave.py` | Checks every `__attribute__((naked))` caller for caller-saved registers read after a `jal` to a C callee that the original callee preserved. | `.venv/Scripts/python tools/audit/audit_callsave.py [ADDR...]` |

---

## 6. Cross-Version & Cross-Game Symbol Porting
> Deep dive: [docs/tools/sigmatch.md](tools/sigmatch.md)

### `tools/sigmatch.py`
Builds and matches the portable relocatable MIPS R5900 signature database (`symbols/function_signatures.json`). Wildcards `J`/`JAL` targets, `$gp` offsets, and `lui+lo16` RAM pointers while keeping MMIO addresses, float constants, and PC-relative branches exact, followed by iterative call-graph propagation, opcode/fuzzy fallbacks, and majority-vote global data porting.

```powershell
# Rebuild signature DB from reference ELF + symbols/*.csv
.venv/Scripts/python tools/sigmatch.py build

# Port symbols to PAL/JP revision or another PS2 game (works with or without Ghidra CSV)
.venv/Scripts/python tools/sigmatch.py match path/to/SLES_501.34 --out-dir work/port_sles
.venv/Scripts/python tools/sigmatch.py match path/to/OTHER_GAME.ELF --sdk-only --out-dir work/port_sdk

# Inspect a function's masked signature or run relocation self-test
.venv/Scripts/python tools/sigmatch.py inspect sceGsResetGraph
.venv/Scripts/python tools/sigmatch.py self-test --mutate 25
```
- **Exports:** `function_map.csv`, `data_map.csv`, `ps2recomp_stubs.toml`, `ghidra_symbols.csv`, `match_report.json`.

---

## 7. Live PCSX2 Automation & Boot Debugging
> Deep dive: [docs/tools/pcsx2-automation.md](tools/pcsx2-automation.md)

*(All tools in this section require PCSX2-MCP with DebugServer enabled in `config.toml [pcsx2]`.)*

- **`tools/drive.py`**: Launches PCSX2 headless, patches `scePadRead` (`0x0010EBF0`) to read a RAM mailbox (`0x000F0000`), and sends button/analog inputs (`launch`, `press`, `hold`, `stick`, `release`, `shot`, `kill`).
- **`tools/campaign.py`**: Drives the retail game automatically through menus and races while rotating breakpoints across unsampled functions to capture `work/difftest/<ADDR>/sNNN.json` samples.
- **`tools/boot_check.py`**: Boots a target ELF in PCSX2, periodically samples EE PC/stack for symbolized backtraces, and optionally captures the PCSX2 window to PNG (`--shot`).
- **`tools/bisect_boot.py`**: Delta-debugging binary search over function subsets to isolate which C function(s) break boot in PCSX2 (`--pool`, `--verify`, `--base-all`).

---

## 8. Reusable PS2 → C Translation Loop (For New Games)
> Deep dive: [docs/tools/translation-agent.md](tools/translation-agent.md)

- **`tools/agent.py`**: Full function-by-function translation CLI (`init`, `status`, `next`, `check`, `validate`, `loop`, `pcsx2`, `note`) supporting `--backend manual | opencode | gemini` and optional live `--behavior` verification.
- **`tools/prompts/translate.md`**: System prompt rules injected into every translation prompt (calling conventions, `$gp` macros, EE float rounding, naked asm policy).
- **`tools/ghidra/export_decomp.ps1`** + **`ExportDecomp.java`**: Headless Ghidra export of decompiled C hints into `work/ghidra/<ADDR>.c`.
  ```powershell
  .\tools\ghidra\export_decomp.ps1 -Elf path\to\SLUS_XXXXX -GhidraHome path\to\ghidra -JavaHome path\to\jdk-21
  ```

---

## 9. Test Suites
> Deep dive: [docs/tools/test-suites.md](tools/test-suites.md)

- **`tests/run_tests.py`**: Main offline test runner (unit tests for R5900/VU0/IPU/signatures/subsystems + integration tests for ABI invariants, call trees, and savestate lockstep).
  ```powershell
  .venv/Scripts/python tests/run_tests.py
  .venv/Scripts/python tests/run_tests.py --suite unit --module test_signatures
  .venv/Scripts/python tests/run_tests.py --suite integration --coverage-report
  ```
- **`tests/sandbox/run_sandbox_tests.py`**: Live PCSX2 A/B test suite running deterministic scenarios (physics, stunts, powerups, props, AI, tracks/UI) on both retail and full-C ELFs with `mods/debug_sandbox`.
- **`tests/harvest_branch_vectors.py`**: Offline corpus-guided branch-vector harvester for `tests/unit/test_deep_branch_coverage.py`.
- **`tests/vu_exit_report.py`**: Audits VU0 exit/register invariants across VU0-using functions.

---

## 10. Core Library (`ps2tr/`)
> Deep dive on the R5900 / VU0 / IPU interpreter: [docs/tools/r5900-interpreter.md](tools/r5900-interpreter.md)

| Module | Responsibility |
|---|---|
| `ps2tr/__init__.py` | `ROOT`, `load_config()` (`config.toml`), `load_opt_levels()` (`symbols/opt_levels.json`) |
| `ps2tr/binary.py` | Retail ELF reader, function table loader, Capstone R5900 disassembler |
| `ps2tr/compiler.py` | `ps2dev` GCC / `as` / `ld` wrapper applying `names.to_canonical`, `gcc_src`, and `gcc_stack` |
| `ps2tr/gcc_src.py` | Rewrites decimal float literals to exact hex floats (fixes GCC's R5900 round-to-zero bug) |
| `ps2tr/gcc_stack.py` | Rounds EABI stack frames to 16-byte alignment + optional original frame-size parity |
| `ps2tr/names.py` | Bidirectional symbol map (`symbols/function_map.csv`, `data_map.csv`) and `source_path()` |
| `ps2tr/signatures.py` | Relocatable MIPS R5900 instruction masking, DB builder, 4-stage matcher, and exporters |
| `ps2tr/r5900.py` / `vu0.py` / `ipu.py` / `mpeg_tables.py` | Pure-Python reference R5900 + VU0 + IPU/DMA interpreter |
| `ps2tr/r5900_fast.py` / `r5900_fast.cpp` / `ipu_native.h` | Auto-compiled C++ fast interpreter (~50–200× faster, bit-exact with Python reference) |
| `ps2tr/compare.py` / `protos.py` | Machine-code similarity scorer and shared C prototype parser |
| `ps2tr/pcsx2.py` / `emulator.py` / `behavior.py` | PCSX2-MCP DebugServer client, lifecycle manager, and live behavioral equivalence tester |
| `ps2tr/llm.py` / `memory.py` | Pluggable LLM backends and persistent state for `tools/agent.py` |
