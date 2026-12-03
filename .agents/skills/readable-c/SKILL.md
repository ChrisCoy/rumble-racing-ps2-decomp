---
name: readable-c
description: >-
  Make the translated Rumble Racing C (work/<ADDR>/candidate.c) readable for
  humans - readable function/global names, clean locals, structs, constants,
  comments - WITHOUT changing the compiled binary. Maintains
  symbols/function_map.csv (func_XXXXXXXX -> readable name) and gates every edit
  with tools/readable.py verify. Use when asked to rename functions, clean up /
  humanize / document decompiled-looking code, or continue the readability
  phase. With no arguments or `auto` it runs ONE unattended tick (see Autonomous
  mode); paired with `/schedule` (or the `schedule` tool) it repeats until the
  work runs out.
---

# Readable C: humanize the translated code, binary unchanged

Working directory for every command and relative path below:
`the repository root`
(paths such as `tools/readable.py`, `work/<ADDR>/`, `include/readable/`, `symbols/`, `memory/` are relative to it).
Usage / arguments after `/readable-c`: `[auto | ADDR ... | N | --module M]`.

The 2172 translated functions are behaviour-proven against the original game (difftest replay/vary/tree) and build into a
byte-reproducible ELF. This phase only changes how the C *reads*. **The compiled result must not change.**
Everything below exists to make that checkable instead of hoped-for.

## How the binary stays identical
- `work/<ADDR>/candidate.c` is the only source GCC builds (`src_c/` is a stale copy: never edit it). Never rename or move
  these files/directories: the build, difftest and linker script are keyed on the address.
- Readable names are an **alias layer**: `symbols/function_map.csv` (and optional `symbols/data_map.csv`) map
  `func_XXXXXXXX` / `D_XXXXXXXX` -> readable name. `ps2tr/compiler.py::compile_c` maps readable identifiers back to the
  address names right before GCC (`ps2tr/names.py`; strings/comments untouched), so symbols, relocations, trampolines and
  every tool keyed on `func_XXXXXXXX` see exactly what they always saw. The map is also the artifact other projects reuse
  (ps2recomp output is deterministic per binary; the key is the address).
- `memory/readability_baseline.json` holds, per function, a name-insensitive hash of the compiled object (sections,
  relocations, global symbols) and the sha256 of the full ELF built from the baseline sources. `tools/readable.py verify`
  recompiles in a scratch dir and compares. A readability edit that moves one instruction, one data byte or one
  relocation FAILS the gate. Comments, local/param names, whitespace, struct *names*, macro aliases normally pass;
  restructuring control flow, introducing temporaries, changing a type's width/signedness or the order of
  evaluation often does not.

## Commands (always `.venv/Scripts/python tools/readable.py ...` from `ps2-code-recomp-translation/`)
| Command | Use |
|---|---|
| `status [--write]` | progress numbers; `--write` refreshes the auto block in `memory/READABILITY.md` |
| `next [N] [--kind c\|asm] [--order ready\|fanin\|small\|smell] [--module M]` | work queue (default: leaf-first, most-called first) |
| `show ADDR` | map row, callers/callees with readable names, doc comment, hint files |
| `brief ADDR [ADDR ...] [--lines N]` | header line + source of SEVERAL functions from ONE scan (`show` / `callers` / `callees` rescan every file, ~10 s each): use it to read a whole window |
| `callers ADDR` / `callees ADDR` | call graph by readable name |
| `rename TARGET NAME [--confidence C --module M --note T]` | TARGET = ADDR, `func_X` or `D_XXXXXXXX`. Atomic: edits the map and every source that mentions the symbol, runs the gate on the touched files, restores everything if it fails. `NAME -` reverts |
| `rename-batch FILE` | CSV lines `TARGET,NAME[,confidence[,module[,note]]]`: one gate run for the whole batch (prefer this over many single renames) |
| `globals [N]` | most-referenced global data still named `D_XXXXXXXX`: name these early, they appear everywhere |
| `sdk-names [--apply N]` | Ghidra/SDK-recognised names (`sceGsSyncV`, `sceMpegInit`...) not yet applied |
| `verify [ADDR...] [--changed] [--all] [--full]` | the gate. Default = files changed since last verified. `--full` also rebuilds the whole ELF and compares its sha256 |
| `set ADDR --status named\|cleaned\|done [--module M --note T]` | metadata; promoting to cleaned/done re-runs the gate and refuses on FAIL |
| `check` | map consistency (duplicates, bad names, stale address names) |
| `foreign [ADDR...]` | files whose code differs from git HEAD beyond renames/comments (`git status` cannot tell: every rename marks a file modified). Empty = every file is yours to edit |
| `clusters [N] [--window HEX] [--min-todo K]` | address windows ranked as work units (subsystems are contiguous); parked functions are skipped |
| `guard begin\|end\|status\|reset [--full]` | safety rails of the unattended loop (see Autonomous mode) |
| `baseline --force` | re-record the reference. ONLY after a deliberate behaviour change that was proven by difftest; say so in the journal |

`readable_try.py ADDR [variant.c ...] [--diff]` compiles alternative spellings of one function (same flags and per-function opt as the build)
against the baseline asm: use it when an overlay fails the gate (typed `mgr->fonts[i]` makes GCC fold the base offset differently), never
a blanket `-O1`.

`verify --accept ADDR` re-records one object after a *deliberate* codegen change; never use it to silence a readability failure.

## Per-function workflow
1. **Pick**: `next N` (or the ADDRs you were given) -> `show ADDR`. `git status` cannot tell your edits from someone
   else's (every rename marks a file modified), so run `tools/readable.py foreign ADDR`: it lists files whose code differs from HEAD
   beyond renames/comments. Empty is the normal case (checked 2026-12-02: 0 of 953 modified files), meaning the file is yours to
   edit; a listed file has foreign uncommitted work: rename only, leave the body alone. First body edit of a file:
   copy `work/ADDR/candidate.c` to `work/ADDR/candidate.pre_readable.c` (once; it is the diff base for review and your rollback).
2. **Understand before naming.** Evidence, in order of strength: (a) SDK/library identity (`ghidra_name`, sigscan, known
   `sce*`/libc/newlib shapes); (b) strings the function references (`ps2-recomp_ghydra` MCP: `data_list_strings`, `xrefs_list`); (c) who calls
   it and what they do with args/return (`callers`, read two callers); (d) the body itself (which globals/struct fields it
   touches, which callees it calls); (e) `work/ghidra/ADDR.c`, `work/obj/ADDR.s`, `work/difftest/ADDR/` samples for real
   values (read-only). Never rename on a hunch you cannot state in one sentence of evidence.
3. **Name it.** `rename ADDR name --confidence sdk|certain|likely|guess --module M --note "evidence"`. Unknown purpose after a
   real look: leave `func_XXXXXXXX`, add `--note` via `set`; an honest address name beats a wrong readable one.
   Name callees you just understood too (same batch).
4. **Clean the body** (this is where the gate earns its keep; do ONE kind of edit at a time, verify between kinds):
   - Locals/params: decompiler names (`iVar6`, `uVar15`, `param_1`, `auStack_c0`, `unaff_s0_lo`) -> role names
     (`car`, `racer_idx`, `slot`, `frame_count`). Pure renames never change code.
   - Struct overlays: replace `*(u8 *)(p + 0x24B)` with `p->field`. Define structs in `include/readable/<topic>.h`
     (a subdirectory: `deps_mtime` only globs `include/*.h`, so these don't force a full rebuild). Every field the asm
     touches gets `_Static_assert(offsetof(S, f) == 0x..)`; keep exact widths/signedness/`volatile`; pad unknown ranges
     (`u8 _unk_24C[3];`). Name fields from usage; unknown ones `unk_XXX` with the offset.
   - `$gp` slots: `GP8(0xA80)` / `GP32(0x120C)` stay in `ps2types.h`; give them names with codegen-neutral macros in
     `include/readable/gp_globals.h` (`#define g_racer_count GP8(0xA80)`), one per offset, never a new variable.
   - Constants: magic numbers -> `enum`/`#define`, same value and type (`0xFA1` stays an int constant). Floats keep
     their hex/decimal literal; the build rewrites decimals to exact hex.
   - Control flow: `goto` -> `for/while/switch` only if the gate agrees; Metrowerks loop shapes are often kept on
     purpose. If it fails, revert that edit and keep the goto with a label that says what it is (`retry_pick:`).
   - Docs: a `/** ... */` above the function: purpose, parameters, return, side effects on globals, the `@orig
     func_XXXXXXXX` line (the tool adds a one-line `@orig` banner; keep it), workarounds that must NOT be "cleaned"
     (stale-stack padding, `aligned(16)`, naked asm, EE float order). Comment *why*, not what the line does.
   - Formatting: 4-space indent, braces, one statement per line, blank lines between phases. Layout never matters to GCC.
5. **Gate**: `verify ADDR`. PASS -> continue. FAIL -> bisect your own edits (revert the last one, re-verify); compare
   `work/obj/ADDR.s` with the scratch `.s` if needed; if one change cannot be made binary-neutral, keep the old form and add
   a `/* kept as-is: matching codegen */` comment. Never edit flags, `ps2types.h`, `compiler.py` or the baseline to pass.
6. **Record**: `set ADDR --status cleaned` (re-runs the gate). `done` = cleaned and every identifier/constant either has a
   meaningful name or a comment saying why it is unknown. Append one line to `memory/READABILITY.md` Journal and any
   reusable rule to Lessons; run `status --write` at the end of a batch.

After editing a shared header under `include/readable/`, run `verify --all` (about 1.5 min) because every includer can change.
Before handing work back: `verify --changed` must be clean, and for a big batch also `verify --full` (full ELF sha256 equal).

## Naming conventions (details and the module list live in `memory/READABILITY.md` > Conventions)
- Functions: `module_verb_object` snake_case, unique program-wide, e.g. `race_update_car_physics`, `gfx_flip_draw_buffers`,
  `frontend_dispatch_screen`, `math_vec3_normalize`, `heap_free`. SDK/library functions keep their exact SDK name
  (`sceGsSyncV`, `sceMpegInit`, `memcpy`-style libc names) with `--confidence sdk`.
- Globals: `g_` + snake_case (`g_race_state`, `g_track_id`); tables `g_xxx_table`; constants UPPER_SNAKE.
- Types: `PascalCase` structs (`Car`, `RaceConfig`); fields snake_case. Booleans read as questions (`is_human`).
- The tool refuses names that equal ANY identifier already in the sources/headers (the alias layer is token based, so a
  collision would silently remap a local variable). A module prefix usually fixes it.
- Confidence is data, not decoration: `sdk` (recognised library function) > `certain` (strings/asserts/unambiguous behaviour)
  > `likely` > `guess`. Revisit `guess` names whenever you learn more (`rename` again; the old name is replaced everywhere).

## Hard rules
- Behaviour is frozen. If you spot a bug, do NOT fix it here: add a line under "Bugs spotted" in `memory/READABILITY.md`
  (address, what, why you think so) and tell the user. Fixes belong to the difftest workflow (`IDEA_SINGLE_CHAT.md`) and need
  a deliberate re-baseline.
- `__attribute__((naked))` / `__asm__` bodies (36 naked functions + inline asm in ~157 files): rename and document only;
  never reformat or reorder the asm text.
- Keep prototypes exactly as declared (EABI int/float argument counts); `tools/proto_lint.py --quiet` must stay clean.
- No git commit/push/reset/checkout unless the user asks. Revert only your own edits (`candidate.pre_readable.c`).
- Do not drive PCSX2 (`tools/campaign.py`, `tools/difftest.py record`, `ps2-recomp_pcsx2` MCP tools) from this phase; `ps2-recomp_ghydra` / `rea` MCPs are read-only aids.
- Several agents may work in parallel on DISJOINT address lists; renames serialize through a lock. Never edit a file that is
  not on your list except through `rename`/`rename-batch`.

## Autonomous mode: `/readable-c` or `/readable-c auto` (no human in the loop)
No arguments, or `auto`, is ONE TICK of unattended work; ADDR / N / `--module M` still mean "do exactly that". Started with
`/schedule` (or self-scheduled via the `schedule` tool) the ticks repeat until the work or the guard runs out. All state lives in files
(`memory/READABILITY.md` Next step / Subsystem notes / Lessons / Journal, `memory/readability_auto.json`), so a tick must work from a
cold context: read those first, never rely on what you remember.

Tick protocol:
1. `tools/readable.py guard begin`. Exit 3 / `STOP: ...` = end the loop: do NOT schedule another tick, say why in one line.
   `FIX FIRST ...` = repair those objects before anything else (revert the file to `candidate.pre_readable.c` if you must).
2. Pick ONE work unit, in this order: (a) the unfinished subsystem named in "Next step"; (b) the top row of `tools/readable.py clusters`;
   (c) `next --status named` promotions and struct overlays of a finished subsystem; (d) `globals`, once their consumers are understood.
   Work in subsystems, not random functions: read the whole window (callers, callees, neighbours) before naming anything.
3. One batch = about 15-25 functions or ~40 minutes, whichever comes first (never more than 25 function bodies edited per tick, so a
   tick stays reviewable). Per-function workflow, evidence rules and naming conventions are unchanged. Purpose unproven after a real
   look = `set ADDR --note "... NOT named"`: `next` and `clusters` then skip it. Decide, note, move on: never ask a question.
4. Binary rule: `verify` after every kind of edit. A failing gate: up to 3 alternative spellings with `readable_try.py`; otherwise put
   the old form back (`candidate.pre_readable.c` or the text you replaced) with `/* kept as-is: matching codegen */`. Never `--accept`,
   never re-baseline.
5. Record: `set --status`, ONE Journal line (tick number, unit, counts, skipped and why), a Lesson line if you learned a reusable rule,
   a Subsystem-notes entry if you mapped a data layout, and update "Next step".
6. `tools/readable.py guard end` must print `guard: OK` (it runs the gate on every changed file, the map check, the `proto_lint` comparison,
   the full-ELF comparison every 3rd tick, and refreshes the progress block). Exit 1 = fix the listed objects now (one retry) and run
   `guard end` again. Exit 2 = HARD STOP (full ELF differs although every object passed, or the build failed): stop, report, touch nothing.
7. Next tick: if running in a self-paced autonomous loop, call `schedule` with `DurationSeconds` 60-120 and `Prompt: "/readable-c auto"`
   and end the turn with a report of at most 5 lines (unit, counts, gate result, next unit). If nothing is left to do (`clusters` empty,
   no `named` left worth promoting), create `memory/READABILITY_STOP` with the reason `queue exhausted`, report, and do not schedule.

Extra limits in autonomous mode (on top of the Hard rules): edit only `work/<ADDR>/candidate.c`, `include/readable/*.h`, `symbols/`,
`memory/READABILITY.md` and the readability tools themselves (`readable*.py`, only when the tool is wrong, and say so in the Journal);
no subagents (`invoke_subagent` / `run_workflow`); no commits. Pause the loop by creating `memory/READABILITY_STOP` (any text); resume with `tools/readable.py guard reset`.
Optional cap: `"max_ticks": N` in `memory/readability_auto.json` (0 or absent = unlimited).
