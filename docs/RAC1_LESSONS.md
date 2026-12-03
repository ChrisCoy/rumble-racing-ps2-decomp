# Lessons from RAC1-native (Ratchet & Clank PS2 -> native PC port) applied to Rumble Racing

Source: https://github.com/RAC-Native/rac1-native-game, `docs/` (overview.md first, then oracle.md, decisions.md,
architecture.md, history.md, port-inventory.md, platforms.md). Read 2026-11-22. That project ported a whole PS2
game, function by function, from 19 May to 10 Oct 2026; nearly all of the speed came after 1 Oct, when they started
*proving* every port against the original in an R5900 interpreter. Our `difftest.py` is the same idea, so most of
their method fits us directly.

## Their method in one paragraph (overview.md)
Non-matching, port-style decompilation (as OpenGOAL did for Jak): readable code, one function per original
function, same control flow, same state at the same addresses, proved by behaviour, not by bytes. The proof
("the oracle") runs the ORIGINAL function in an R5900 interpreter from a RAM snapshot, then the port from the same
snapshot; the whole 32 MB RAM + scratchpad and the return value must be identical. A port that differs "is not done,
however plausible it looks".

## Porting rules (overview.md "The porting rules") - adopted, see prompts/translate.md
1. Right function: evidence that the address is what you think (callers, xrefs, a PCSX2 trace).
2. Same control flow: every branch of the original present, in the same order. Never drop a branch because the
   samples do not reach it, never replace it with a guess.
3. Same state, same place: read/write globals and struct fields at their original addresses. No private copies.
4. Every constant is quotable: each number appears in the original code or data (exact hex for floats).
5. Callees: call the original by address; never write a guess of what a callee does.
6. Labels are claims: "MATCH"/"done" only after the oracle proved it.
7. Proof: same memory writes + same return value on recorded states AND on varied states.

## What we adopted (2026-11-22)
| RAC1 idea | Our tool |
|---|---|
| Oracle: original vs port in an interpreter | already had: `difftest.py record/replay` + `ps2tr/r5900.py` |
| Each check "varies the state the function reads" (state byte, timer, pad, seed, position), many cases per snapshot; `ORACLE_SEED`, `ORACLE_FOCUS` | NEW `difftest.py vary ADDR [--cases N --seed S --focus s001:7 --save N]`: mutates the RAM words / args the original actually reads (weighted to the function's own reads, plus the function's own compare constants and lui/ori masks), coverage-guided (cases that reach new original instructions become parents). Prints coverage of the original and the never-executed ranges. |
| Native trial guard: reject states the original itself cannot run | `vary` rejects cases where the ORIGINAL errors / blows the budget (`--strict` also rejects reads of RAM the sample never captured; by default those read as zeros on both sides and still compare) |
| "A frame's worth of game code from a memory image" (batch 440: the main loop pass vs the port) | NEW `difftest.py tree ADDR [--bisect] [--orig A,B] [--ignore A,B]`: the WHOLE C build (`build_full_elf.py --base 0x0A000000 --image-only`, ~15 s incremental) with trampolines at every original entry, run from ADDR's samples vs the original. Prints the first call where the two call sequences part (callee, its declared int args, call site in orig vs C). `--bisect` sends C functions back to original code (no relink) until it matches: names the culprit. Catches what per-function replay cannot: C->C prototypes, stale-stack dependencies, states the callee's own samples never had. |
| `ORACLE_STACK=1`: where the original stops | `tree` on a budget overrun prints the hottest functions of the last 4096 pcs and the last calls (where the C loops / hangs). |
| Reference batches run before every merge | After a batch of fixes: `replayall --changed`, `varyall --changed`, and `tree` on the top-level functions (e.g. 001CB1B0, 00184A60, the race frame update once it has samples). |
| ADR 11: EE add/sub/mul (and ACC ops, VU) round toward zero, no denormals; DIV.S / SQRT.S / RSQRT.S round to NEAREST (PCSX2 `FPUDiv.Roundmode = 0`, confirmed in our Documents/PCSX2/inis/PCSX2.ini); a 1-ulp difference hung a Vendor forever | `ps2tr/r5900.py`: div/sqrt/rsqrt now round to nearest (x/0 = +-FLT_MAX with sign(fs)^sign(ft), sqrt(-0) = -0); add/sub/madd/msub and VU0 FMAC adds use `add_rz` (exact toward-zero: the old double-then-chop was 1 ulp off for opposite-sign operands >29 binades apart, ~1/3 of such random cases). Replay of all 205 sampled DIV/SQRT functions: no verdict changed. |
| `-ffp-contract=off`, `-frounding-math`, no `-ffast-math` | ps2dev GCC flags already have `-ffp-contract=off`. Never let a compiler fuse `a*b+c` or replace `x/y` with `x*(1/y)`: the EE rounds them differently. |
| Port inventory: every function classified (ported / reached not ported / never reached) from runtime evidence | our equivalents: state.json + `_report.json` (MATCH/UNTESTED/MISMATCH) + `_vary_report.json` + coverage campaigns (COVERAGE_TASK.md). |
| Machine-translated files (`tools/codegen/mips2cpp.py`): code too hard to hand-port is transliterated instruction by instruction, keeps the PS2 float rules by construction, and is still proved | our "verbatim naked" fallback (`naked_from_asm.py`) is the PS2-target equivalent. A mips2c-style generator would only matter for a native (non-PS2) build. |
| Decision 2/3: no invented code; a missing part does nothing visibly rather than being papered over | same spirit: never "fix" a hang by guessing; find the diverging function with difftest/tree. |

## First results of the new tools (2026-11-22)
- `vary` found a latent bug in 00131150 (replay MATCH on all 3 samples): C did `**(s32**)sub_ptr`, the original
  `lw s1,0(s1)` once (0x131378) - only on the init path (*(a0+0x178)==0) the samples never took. Fixed; coverage of
  the original 82/574 -> 269/574 insns, all varied cases MATCH.
- `tree 001CB1B0` (replay MATCH): the whole-C tree diverges; `--bisect` (7 runs, 7 s) named 001C1A20 (MATCH on its
  1 sample); `tree 001CB1B0 --orig 001C1A20` MATCHes. First call divergence: orig calls func_0012C750 from
  001C1A20+0x18C, C calls func_00109620 (a different branch in the DMA flush path); `vary 001C1A20` also fails
  (count = -1 -> different scratchpad write). OPEN: fix 001C1A20.
- `tree 00184A60` (FrontEnd, naked/verbatim): only $v0 differed (memory identical). `--bisect` (7 runs) named
  001A5C30: the original returns 0 (paddub v0,zero,zero at 0x1A5DBC) but the C was void; 00184A60 ends with its loop of
  001A5C30 calls and returns that leftover $v0 to its caller. Fixed (s32, return 0); tree 00184A60 now MATCHes.
  replay never compared $v0 for void C functions -> it now prints a NOTE when the original returns a constant.
- The "first call divergence" line can be benign (here C 0012A060 made extra idempotent calls, memory unchanged):
  the memory/v0 diff decides, and `--bisect` is the authoritative pointer.

## What does NOT transfer
- Their native renderer (MRP), coroutine for vsync waits, IOP sound mirror, per-level overlays: native-port concerns;
  our build still runs on PS2/PCSX2 hardware.
- `RAC1_RAMHASH` frame-by-frame RAM hashes need a deterministic host; two PCSX2 runs of different ELFs are not
  frame-deterministic. Use `tree` in the interpreter instead.
- RAM dumps from `.p2s` savestates (zip, `eeMemory.bin` + scratchpad) give RAM without registers; our samples need the
  registers at a function entry, so keep recording with `difftest.py record` / `campaign.py`.
