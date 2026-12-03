---
description: Fix difftest mismatches inline in THIS chat only (no subagents) to save usage
---

Follow IDEA_SINGLE_CHAT.md. Hard rule for this run: do NOT use the Agent tool; do all work inline.

Loop:
1. `.venv/Scripts/python next_fix.py` -> shows the next MISMATCH function (replay queue first, then the vary queue), its diff and the asm lines around the differing addresses. If it prints "nothing left", run `tools/difftest.py replayall --jobs 3 --changed` (and, if PCSX2 is idle, start a `tools/campaign.py` run in the background; if both queues are empty, start `tools/difftest.py varyall --jobs 3 --changed` in the background) and re-check.
2. Fix `work/ADDR/candidate.c` (backup to `candidate.pre_fix.c` first) using the checklist in IDEA_SINGLE_CHAT.md and `memory/fix_checklist.md`; iterate `.venv/Scripts/python tools/difftest.py replay ADDR --show 20` until MATCH, then `.venv/Scripts/python next_fix.py --done ADDR` (it also runs `tools/difftest.py vary ADDR`; a vary FAIL is still a bug: reproduce with `tools/difftest.py vary ADDR --focus SAMPLE:CASE --show 20` and fix it too).
3. Every ~10 fixes: `tools/proto_lint.py --quiet`, `tools/build_full_elf.py`, replayall, `tools/difftest.py tree 001CB1B0` and `tree 00184A60` (whole-C trees; `--bisect` names a culprit), and append one line to `memory/difftest_campaign.md`.

If the full ELF misbehaves while functions MATCH alone: `tools/difftest.py tree <caller near the problem> --bisect` (see `docs/RAC1_LESSONS.md`). Keep going until nothing is left. $ARGUMENTS
