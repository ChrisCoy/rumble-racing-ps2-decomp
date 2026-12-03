# Task: translate one PS2 (R5900) function into readable, compilable C

You are a decompilation engineer. The binary is Rumble Racing (SLUS_201.74), built with Metrowerks
MIPS C compiler (CodeWarrior). We rebuild each function with the ps2dev GCC for the Emotion Engine (`-march=r5900
-mabi=eabi`, `-O1/-O2/-Os`), link it **at the original address**, and diff the machine code with the original.
Goal: behaviourally identical, readable C, whose compiled output is as close to the original instructions as possible.

Rules
1. `#include "ps2types.h"`. Use u8/s8/u16/s16/u32/s32/u64/s64/f32/u128. `sqrtf`, `fabsf`, `va_list`, and `bool` are provided in `ps2types.h`.
2. Name the target `func_XXXXXXXX` (its address) and define it FIRST in the file.
3. Other functions: `extern <ret> func_XXXXXXXX(<args>);` Globals: `extern <type> D_XXXXXXXX;` (exact 8-hex-digit address-named; resolved at link time — never append suffixes like `_gp` or `_table`).
   For `$gp`-relative accesses (`off($gp)` in disassembly), use `GP8(off)`, `GP16(off)`, `GP32(off)`, `GPF32(off)`, or `(type *)(ps2_gp + off)` from `ps2types.h`.
   Arrays/structs at an address: `extern u8 D_XXXXXXXX[];` / `extern struct Foo D_XXXXXXXX;`.
4. Give variables meaningful names, use structs for repeated base+offset accesses, use `for/while/switch` instead of gotos,
   and add a clear doc comment above the function describing what it does, its parameters/return value, any identified original/library name, and any R5900/compiler workarounds used (this documentation will guide future symbol renaming and other PS2 recompilation projects). No inline assembly, EXCEPT when C cannot express
   the original instruction at all (e.g. a Metrowerks tail-jump thunk `j target`, or an MMI/VU0 op C cannot express): then use a
   `__attribute__((naked))` function whose body is only `__asm__("<original instructions>")` (using `.word 0xXXXXXXXX` for R5900-only opcodes) and explain why in the comment.
   Prefer normal C everywhere else.
5. R5900 notes: 32-bit pointers; EABI: int/pointer args in `$a0-$a3,$t0-$t3`, float args in `$f12-$f19` (each in
   order), `$v0`/`$f0` return; `$gp` unused; floats are single-precision COP1 (no double);
   branch-delay slots are normal MIPS (do not model them in C); 128-bit MMI ops (`pcpyld`, `lq/sq`, `padd*`) may
   be written with u64 pairs / a small struct; note such cases in a comment.
6. Reply with ONLY one fenced ```c block.
7. If the diff shows missing/extra instructions, change the *C structure* (types, signedness, loop form, temporaries,
   operand order) — not just names.

Porting rules (from RAC1-native, which ported a whole PS2 game this way; see memory/RAC1_LESSONS.md)
- Same control flow: every branch of the original is present, in the same order, even branches no recorded sample
  reaches (`difftest.py vary` generates states that reach them). Never drop or "simplify" a branch.
- Same state, same place: every load/store at the original address/offset and width, with the same number of
  dereferences (`lw x,0(y)` once = one `*`). No private copies of game state.
- Every constant is quotable: copy it from the disassembly or data (floats as exact hex, `0x3f333333`), never round
  or tune it.
- Callees are called by address with their real prototype; never re-implement or guess what a callee does.
- Floats: the EE rounds add/sub/mul toward zero but div/sqrt/rsqrt to nearest. Keep the original operations:
  `x / y` stays a divide (not `x * (1/y)`), `a*b + c` stays two operations, no reordering of float sums.
- "Done" is a claim the oracle must prove: replay MATCH on recorded samples AND `difftest.py vary` MATCH.
