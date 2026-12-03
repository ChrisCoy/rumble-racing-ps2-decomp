# Rumble Racing (PS2, `SLUS_201.74`) — Decompiled C Codebase & Toolchain

Readable, recompilable C source code for all **2,172 functions** of *Rumble Racing* (PlayStation 2, USA `SLUS_201.74`), compiled with the `ps2dev` Emotion Engine (`mips64r5900el-ps2-elf-gcc`) toolchain and verified against the original R5900 machine code via an offline bit-exact R5900/VU0/IPU differential testing oracle.

> **Legal Notice:** This repository contains **only clean-room / decompiled C source code, symbol maps, and open-source tooling**. It includes **no copyrighted game assets, retail binaries, BIOS files, disc images, or retail machine-code dumps**.
>
> To compile a bootable PS2 ELF/ISO, run differential tests, or build the cross-version signature database, **you must provide your own legally owned copy of *Rumble Racing* (PlayStation 2, USA — `SLUS_201.74`)**.

---

## Repository Layout

| Path | Purpose |
|---|---|
| `src/` | Organized readable C sources (2,172 functions, mapped by `symbols/function_map.csv`):<br>• `src/sdk/` — PS2 SDK & C runtime<br>• `src/engine/` — `core`, `math`, `platform`, `resource`, `stream`, `graphics`, `audio`, `video`<br>• `src/game/` — `main`, `script`, `replay`, `race`, `car`, `physics`, `ai`, `actor`, `track`, `camera`, `hud`, `frontend`, `ui` |
| `include/` | Shared C headers (`include/ps2types.h`, `include/sdk/`, `include/engine/`, `include/game/`) |
| `symbols/` | Symbol maps & build metadata:<br>• `function_map.csv` — `func_XXXXXXXX` → readable name, module, and `src/` path<br>• `data_map.csv` — `D_XXXXXXXX` → readable global data name<br>• `opt_levels.json` — per-function GCC optimization flags (`-O1`/`-O2`/`-Os`)<br>• `readability_baseline.json` — object-hash manifest for binary-neutral readability verification<br>• *(generated locally)* `function_signatures.json` — built from your own ELF via `tools/sigmatch.py build` |
| `ps2tr/` | Core Python library & fast C++ R5900/VU0/IPU interpreter (`binary`, `compiler`, `names`, `signatures`, `r5900`, `r5900_fast.cpp`, `vu0`, `ipu`, `ipu_native.h`) |
| `tools/` | CLI scripts for building, verifying, testing, and symbol porting:<br>• `build_full_elf.py` — compiles all `src/` files and links `work/SLUS_201.74.full`<br>• `build_iso.py` — builds a standalone bootable PS2 ISO from the compiled ELF<br>• `readable.py` / `readable_try.py` — binary-neutral readability gate & rename tools<br>• `difftest.py` / `crosscheck.py` — offline R5900/VU0/IPU differential tester & C++/Python crosscheck<br>• `sigmatch.py` — cross-version / cross-game MIPS R5900 symbol porter<br>• `proto_lint.py` / `sigscan.py` / `audit/` — static ABI & invariant auditors<br>• `campaign.py` / `drive.py` / `boot_check.py` / `bisect_boot.py` — live PCSX2 capture & boot tools<br>• `agent.py` / `ghidra/` / `prompts/` — reusable PS2 → C translation loop tooling |
| `tests/` | Offline unit, integration, and PCSX2 sandbox test suites (`tests/run_tests.py`) |
| `mods/` | Standalone PS2 mods (e.g. `mods/debug_sandbox/`) |
| `docs/` | Technical guides: [RECOMPILATION_GUIDE.md](docs/RECOMPILATION_GUIDE.md), [INLINE_ASM_MIGRATION.md](docs/INLINE_ASM_MIGRATION.md), [NAKED_ASM_MIGRATION.md](docs/NAKED_ASM_MIGRATION.md), [RAC1_LESSONS.md](docs/RAC1_LESSONS.md) |
| `.agents/` / `.claude/` / `.opencode/` / `AGENT.md` | Reusable AI agents, skills, and commands for Antigravity, Claude Code, and OpenCode (`readability`, `readable-c`, `single-chat`) to reuse this workflow on other PS2 games |

---

## Prerequisites & Setup

### 1. Provide Your Own Copy of the Game
Dump your own retail PS2 disc of **Rumble Racing (USA, `SLUS_201.74`)** as a `.bin`/`.cue` (Mode2/Form1 CD image) and extract the main executable `SLUS_201.74` from the root of the disc (for example using 7-Zip, UltraISO, IsoBuster, or `bsdtar`).

You can verify you have the exact matching retail ELF with SHA-256:
```
SLUS_201.74  e3c2c19b5fdeeac9fb1f5a9b893346e7892e564796fa2f74fc40ae17a8ade594
```
> Keep your extracted `SLUS_201.74` and disc `.bin` **outside** this repository (or in a gitignored path) — never commit retail game files.

### 2. Python Environment (Python 3.11+)
```bash
python -m venv .venv
.venv/Scripts/python -m pip install -r requirements.txt
```

### 3. PS2 Emotion Engine Toolchain
Install `ps2dev` GCC (`mips64r5900el-ps2-elf-gcc`) from [github.com/ps2dev/ps2dev](https://github.com/ps2dev/ps2dev).
*(Optional)* MinGW `g++` (or system `g++`) is used to auto-compile `ps2tr/r5900_fast.cpp` for ~50–200× faster offline differential testing.

### 4. Local Configuration (`config.toml`)
```bash
cp config.example.toml config.toml
```
Edit `config.toml` and point it to your local files (`config.toml` is gitignored):
- `[inputs].elf` → path to your extracted `SLUS_201.74`
- `[compiler].gcc` → path to `mips64r5900el-ps2-elf-gcc`
- `[pcsx2].disc` → *(required for `tools/build_iso.py` and live PCSX2 tools)* path to your `Rumble Racing (USA).bin`
- `[pcsx2].exe` → *(optional, for live PCSX2 tools)* path to `pcsx2-qt`

---

## Building

### 1. Build the Full Recompiled PS2 ELF
Compiles all 2,172 C sources under `src/` with `-march=r5900 -mabi=eabi -mlong32 -G0` (matching the original Metrowerks CodeWarrior EABI calling convention, with exact hex-float literals via `ps2tr/gcc_src.py` and 16-byte stack alignment via `ps2tr/gcc_stack.py`) and links them onto your provided `SLUS_201.74` into `work/SLUS_201.74.full`:

```bash
.venv/Scripts/python tools/build_full_elf.py
```

Boot the compiled ELF in PCSX2 with `-elf` (with your retail disc mounted for `cdrom0:` assets):
```bash
pcsx2-qt -batch -elf work/SLUS_201.74.full
```

### 2. Build a Standalone Bootable PS2 ISO
Packages `work/SLUS_201.74.full` into a standalone bootable ISO (`work/RumbleRacing_recomp.iso`) using your original disc image configured in `config.toml [pcsx2].disc`:

```bash
.venv/Scripts/python tools/build_iso.py
```
The resulting ISO can be booted directly in PCSX2 or on real PS2 hardware (e.g. OPL) without needing `-elf`.

---

## Verification & Testing

### Binary-Neutral Readability Gate
Verifies that every C source file compiles to the exact same object hash recorded in `symbols/readability_baseline.json`:

```bash
.venv/Scripts/python tools/readable.py verify --all
```

### Offline Unit & Integration Test Suite
Runs the R5900/VU0/IPU oracle unit tests, ABI/prototype/invariant audits, and signature tests:

```bash
.venv/Scripts/python tests/run_tests.py
.venv/Scripts/python tests/run_tests.py --suite unit
.venv/Scripts/python tests/run_tests.py --suite integration
```

### Differential Testing (Oracle)
| Command | Purpose |
|---|---|
| `tools/difftest.py record ADDR` / `tools/campaign.py` | Record machine states at `ADDR` entry from the original game in PCSX2 |
| `tools/difftest.py replay ADDR` | Compare C vs original R5900 on recorded states (callees = original code) |
| `tools/difftest.py vary ADDR` | Coverage-guided mutation testing derived from recorded states |
| `tools/difftest.py tree ADDR [--bisect]` | Whole-C build vs original call-tree comparison & automatic culprit bisection |
| `tools/crosscheck.py [--n 20] [--ipu]` | Verify the C++ fast backend matches the pure-Python reference interpreter |

---

## Cross-Version & Cross-Game Symbol Porting (`tools/sigmatch.py`)

`symbols/function_map.csv` is indexed by `SLUS_201.74` addresses. To port the 2,172 function names and global data symbols to **another region/version** (e.g. PAL `SLES`) or **another PS2 game** (shared PS2 SDK / runtime libraries):

```bash
# Refresh the portable relocatable MIPS R5900 signature database
.venv/Scripts/python tools/sigmatch.py build

# Match against another PS2 ELF (works with or without a Ghidra CSV)
.venv/Scripts/python tools/sigmatch.py match path/to/SLES_501.34 --out-dir work/port_sles
.venv/Scripts/python tools/sigmatch.py match path/to/OTHER_GAME.ELF --sdk-only --out-dir work/port_sdk

# Inspect a function's masked signature or run the relocation self-test
.venv/Scripts/python tools/sigmatch.py inspect sceGsResetGraph
.venv/Scripts/python tools/sigmatch.py self-test --mutate 25
```

Exports `function_map.csv`, `data_map.csv`, `ps2recomp_stubs.toml`, `ghidra_symbols.csv`, and `match_report.json`.

---

## Documentation

- [docs/TOOLS_OVERVIEW.md](docs/TOOLS_OVERVIEW.md) — **Start here (LLMs & contributors):** tool decision matrix, CLI overview, `ps2tr/` reference, and links to dedicated guides in `docs/tools/`
- [docs/tools/r5900-interpreter.md](docs/tools/r5900-interpreter.md) — **PS2 EE R5900 / VU0 / IPU Interpreter:** PCSX2-derived hardware semantics, dual Python/C++ fast backend, and verification rules
- [docs/tools/debug-sandbox-mod.md](docs/tools/debug-sandbox-mod.md) — **Debug Sandbox Arena & In-Game Trainer Mod:** standalone high-RAM PS2 mod, controls, custom arena zones, and 54-test A/B suite
- [docs/RECOMPILATION_GUIDE.md](docs/RECOMPILATION_GUIDE.md) — Full methodology, R5900/EABI pitfalls, GCC fixes, and oracle verification
- [docs/INLINE_ASM_MIGRATION.md](docs/INLINE_ASM_MIGRATION.md) — Replacing inline COP2/VU0 assembly with portable C
- [docs/NAKED_ASM_MIGRATION.md](docs/NAKED_ASM_MIGRATION.md) — Handling naked R5900/VU0 functions
- [docs/RAC1_LESSONS.md](docs/RAC1_LESSONS.md) — Differential testing & EE floating-point lessons adapted from RAC1-native

---

## Contributors & Acknowledgments

### AI Contributors
- **Claude** (Anthropic) — Reverse engineering, PS2 → C translation, differential-testing fixes, readability refactoring, and tooling.
- **Antigravity** (Google DeepMind) — Reverse engineering, R5900/VU0/IPU interpreter & verification tooling, Debug Sandbox mod, symbol porting (`sigmatch`), and documentation.

### Projects & Research
This project was made possible thanks to the research, methodology, and open-source work from:

- **[mattbruv/rumble-racing-re](https://github.com/mattbruv/rumble-racing-re)** — *Rumble Racing* reverse-engineering research and documentation.
- **[GameBreaker20XX/FullRumble](https://github.com/GameBreaker20XX/FullRumble)** — Static recompilation of *NASCAR Rumble* (PS1, `SLUS-01068`, the direct predecessor to *Rumble Racing*), inspiration for the BYOD workflow and shared engine/series reverse engineering.
- **[RAC-Native/rac1-native-game](https://github.com/RAC-Native/rac1-native-game)** — Oracle-driven differential testing methodology, coverage-guided input variation, and EE floating-point verification insights (see [docs/RAC1_LESSONS.md](docs/RAC1_LESSONS.md)).
- **[PCSX2](https://github.com/PCSX2/pcsx2)** & **[ps2dev](https://github.com/ps2dev/ps2dev)** — Reference R5900/VU0/IPU hardware semantics and the Emotion Engine GCC toolchain.
