# Readability & Binary-Neutral Refactoring (`readable.py`, `readable_try.py`)

Once a function's behavior is proven by `difftest.py`, all cleanup work (renaming functions/globals, naming locals, introducing structs, replacing magic numbers with constants, writing doc comments) must be **strictly binary-neutral**: the compiled R5900 machine code must not change by a single byte.

---

## 1. `tools/readable.py`

Manages `symbols/function_map.csv`, `symbols/data_map.csv`, and the verification manifest `symbols/readability_baseline.json`.

### How Binary-Neutral Verification Works
1. `symbols/readability_baseline.json` stores a name-insensitive SHA-256 hash of every function's compiled `.o` file (code/data section bytes, relocations, and global symbol table) plus the full ELF hash.
2. When `tools/readable.py verify` runs, `ps2tr/compiler.py` maps all readable identifiers back to `func_XXXXXXXX` / `D_XXXXXXXX`, compiles with the exact per-function optimization level from `symbols/opt_levels.json`, and compares the resulting object hash against the baseline.
3. **Any edit that changes even one instruction, constant, or relocation FAILS the gate.**

### Complete Subcommand Reference

#### Discovery & Context (Use `brief`, not shell loops!)
```powershell
# Overall readability progress
.venv/Scripts/python tools/readable.py status

# Pick next N functions to work on
.venv/Scripts/python tools/readable.py next 10 --module physics --order ready

# Read header + source of several functions in ONE scan (fast!)
.venv/Scripts/python tools/readable.py brief 0013A090 0013A6D0 --lines 120

# Detailed view for one function (map row, callers, callees, doc comment)
.venv/Scripts/python tools/readable.py show 0013A090

# Call graph neighbors with readable names
.venv/Scripts/python tools/readable.py callers 0013A090
.venv/Scripts/python tools/readable.py callees 0013A090

# Most-referenced unnamed global data symbols (D_XXXXXXXX)
.venv/Scripts/python tools/readable.py globals 30

# Address clusters ranked as cohesive work units
.venv/Scripts/python tools/readable.py clusters 10
```

#### Renaming Functions & Globals
```powershell
# Rename a function (updates symbols/function_map.csv and all references)
.venv/Scripts/python tools/readable.py rename 0013A090 car_apply_wheel_limits --confidence likely --module car --note "clamps steering & suspension"

# Rename a global data symbol (updates symbols/data_map.csv and all references)
.venv/Scripts/python tools/readable.py rename D_001F1234 g_race_state

# Revert a name back to its address name
.venv/Scripts/python tools/readable.py rename 0013A090 -

# Batch rename from CSV (lines: TARGET,NAME[,confidence[,module[,note]]]) with ONE gate run
.venv/Scripts/python tools/readable.py rename-batch renames.csv

# Apply Ghidra-recognized PS2 SDK names automatically
.venv/Scripts/python tools/readable.py sdk-names --apply 20
```

#### Verification & Map Consistency
```powershell
# Verify specific addresses
.venv/Scripts/python tools/readable.py verify 00100008 0013A090

# Verify all modified files
.venv/Scripts/python tools/readable.py verify --changed

# Full verification across all 2,172 functions + full linked ELF hash
.venv/Scripts/python tools/readable.py verify --all --full

# Check map/source consistency (duplicates, collisions, stale address names)
.venv/Scripts/python tools/readable.py check

# Detect files whose code differs from git HEAD beyond renames/comments
.venv/Scripts/python tools/readable.py foreign

# Update function status/metadata (promoting to cleaned/done runs verify)
.venv/Scripts/python tools/readable.py set 0013A090 --status done --module car

# Re-record baseline (ONLY after an intentional behavior fix proven by difftest!)
.venv/Scripts/python tools/readable.py baseline --force
```

#### Autonomous Loop Guard Rails
```powershell
.venv/Scripts/python tools/readable.py guard begin
.venv/Scripts/python tools/readable.py guard end [--full]
.venv/Scripts/python tools/readable.py guard status
.venv/Scripts/python tools/readable.py guard reset
```
Used by the `.agents/skills/readable-c/SKILL.md` autonomous readability workflow to ensure every unattended tick starts and ends clean.

---

## 2. `tools/readable_try.py`

When `readable.py verify` fails after a refactor (commonly because GCC folds a struct overlay `mgr->fonts[i]` differently from pointer arithmetic `*(u8 **)(p + (i << 2))`), use `readable_try.py` to test multiple candidate spellings quickly and see the exact assembly diff without modifying files in `src/`.

```powershell
# Sanity check current source against baseline
.venv/Scripts/python tools/readable_try.py 0013A090

# Test multiple variant C files and print identical=True/False + asm diff
.venv/Scripts/python tools/readable_try.py 0013A090 work/v1.c work/v2.c --diff
```
- **Tip for LLMs:** Copy the source to a temp file in `work/`, test the spelling with `readable_try.py ADDR work/v1.c --diff`, and only apply it to `src/` once `identical=True`. Always finish with `tools/readable.py verify ADDR`.
