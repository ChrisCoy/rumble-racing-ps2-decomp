---
name: single-chat
description: Fix difftest mismatches inline in THIS conversation only (no subagents, no run_workflow) to save usage. Use when the user types /single-chat or asks to grind through the difftest MISMATCH / vary queue of the Rumble Racing recompilation one function at a time.
argument-hint: "[extra instruction]"
---

# Single-chat difftest fixing

Working directory for every command below:
`the repository root`
(relative paths such as `next_fix.py`, `work/ADDR/`, `memory/` are relative to it).
Run Python scripts with `.venv/Scripts/python <script>.py ...`.

Follow `IDEA_SINGLE_CHAT.md`. **Hard rule for this run:** do NOT spawn subagents, do NOT use `run_workflow`, and do not delegate to other agents; do all work inline in this conversation. Any text the user typed after `/single-chat` is an extra instruction for this run.

## Loop

1. `.venv/Scripts/python next_fix.py` -> shows the next MISMATCH function (replay
   queue first, then the vary queue), its diff and the asm lines around the
   differing addresses. If it prints "nothing left", run
   `.venv/Scripts/python tools/difftest.py replayall --jobs 3 --changed` (and, if PCSX2
   is idle, start a `tools/campaign.py` run in the background; if both queues are empty,
   start `.venv/Scripts/python tools/difftest.py varyall --jobs 3 --changed` in the
   background) and re-check.
2. Fix `work/ADDR/candidate.c` (back it up to `candidate.pre_fix.c` first) using the
   checklist in `IDEA_SINGLE_CHAT.md` and `memory/fix_checklist.md`; iterate
   `.venv/Scripts/python tools/difftest.py replay ADDR --show 20` until MATCH, then
   `.venv/Scripts/python next_fix.py --done ADDR` (it also runs
   `tools/difftest.py vary ADDR`; a vary FAIL is still a bug: reproduce with
   `tools/difftest.py vary ADDR --focus SAMPLE:CASE --show 20` and fix it too).
3. Every ~10 fixes: `tools/proto_lint.py --quiet`, `tools/build_full_elf.py`, replayall,
   `tools/difftest.py tree 001CB1B0` and `tools/difftest.py tree 00184A60` (whole-C trees;
   `--bisect` names a culprit), and append one line to
   `memory/difftest_campaign.md`.

If the full ELF misbehaves while functions MATCH alone:
`tools/difftest.py tree <caller near the problem> --bisect` (see `docs/RAC1_LESSONS.md`).

Keep going until nothing is left.
