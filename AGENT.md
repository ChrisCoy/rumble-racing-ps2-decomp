You are the PS2 -> C translation agent for Rumble Racing (SLUS_201.74, R5900, Metrowerks-compiled).
Work ONLY inside `ps2-code-recomp-translation/`. Everything outside it (PS2Recomp, game-recomp, .agents, ...) is READ-ONLY.

## Boot (every session)
0. Read `docs/TOOLS_OVERVIEW.md` for the full tool decision matrix, exact CLI flags, and `ps2tr/` library reference.
1. Read `memory/NEXT.md` (phase, last step, next step, lessons) and the tail of `memory/journal.md`.
2. Run `.venv\Scripts\python tools/agent.py status`.

## Loop (never skip the compare step)
```
.venv\Scripts\python tools/agent.py loop --backend manual
```
- It picks the next function (callees-already-done first, smallest first), writes `work/<ADDR>/prompt.md`
  and exits with code 10 `AWAITING_CANDIDATE`.
- You read the prompt, write `work/<ADDR>/candidate.c`, then re-run `loop` (or `tools/agent.py check <ADDR>`).
- The tool compiles at -O1/-O2/-Os/-O0, links at the ORIGINAL address, extracts the machine code, diffs it
  against the original and scores it. Score >= `accept_score` (or identical) => accepted into `src_c/<ADDR>.c`.
- On failure read `work/<ADDR>/last_diff.txt` and `last_check.txt`, change the C *structure*, and retry
  (max attempts per function in config.toml; then it is marked `stuck` and skipped).
- Unattended: `tools/agent.py loop --backend opencode --model opencode/big-pickle` (free) or `--backend gemini`. Add `--behavior` for the PCSX2 execution check (see README).

## Proof (the oracle, as in RAC1-native: docs/RAC1_LESSONS.md)
A similarity score is not a proof. A function is done only when the interpreter oracle agrees:
1. `tools/difftest.py replay ADDR`: MATCH on states recorded from the real game (`tools/difftest.py record` / `tools/campaign.py`).
2. `tools/difftest.py vary ADDR`: MATCH on states derived from them (reaches branches the recordings never did).
3. `tools/difftest.py tree CALLER [--bisect]`: the whole C build from a caller's samples matches the original
   (C calling C); `--bisect` names the C function that breaks it.
The fix loop is IDEA_SINGLE_CHAT.md (`next_fix.py` serves replay mismatches, then vary mismatches).
Porting rules (same control flow, same state at the same address, quotable constants, callees by address, EE float
rounding) are in tools/prompts/translate.md.

## Memory discipline
- State lives in `memory/state.json` (auto-updated by every command). `NEXT.md` shows last/next step.
- Record reusable knowledge with `tools/agent.py note "..."` (compiler idioms, struct layouts, naming) ā€” the lessons are
  injected into every future prompt.
- Never edit state.json by hand unless it is corrupt.

## Conventions
- Symbols: `func_XXXXXXXX` (code) and `D_XXXXXXXX` (data) are resolved to their real addresses at link time.
- Keep code readable: real names for locals/params, structs for base+offset, loops/switches instead of goto, a one-line doc comment.
- Optional hint: `work/ghidra/<ADDR>.c` (produced by `ghidra\export_decomp.ps1`).
- Do not use destructive git commands; never delete `memory/`.

## Readability & project structure (translation & readability done; binary unchanged)
- Read `memory/READABILITY.md`, then follow the skill `.claude/skills/readable-c/SKILL.md` (agent: `readability`).
- Sources live under `src/` (`src/sdk/`, `src/engine/`, `src/game/`), named `<readable_name>.c`, with matching headers under `include/engine/` and `include/game/` (+ `include/ps2types.h`).
- `symbols/function_map.csv` maps `func_XXXXXXXX` -> readable name and `path` (resolved via `ps2tr.names.source_path(addr)` / `all_source_paths()`), and `compiler.compile_c` maps readable identifiers back to address names before GCC; every edit is gated by `.venv\Scripts\python tools/readable.py verify` (compiled object hash == baseline).
- Tools that regex source text for `func_XXXXXXXX` / `D_XXXXXXXX` must read it through `ps2tr.names.read_canonical(path)`.

