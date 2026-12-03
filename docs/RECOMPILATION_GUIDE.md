# PS2 (R5900) Static Recompilation & Translation Guide

This document records the methodology, tooling, pitfalls, and solutions discovered while translating **Rumble Racing (`SLUS_201.74`)** from PS2 R5900 machine code into readable, recompilable C. It is intended as a reusable reference for future PS2 recompilation projects.

---

## 1. Pipeline Overview

1. **Binary & Decompilation Extraction:**
   - The target ELF (`SLUS_201.74`, compiled with Metrowerks CodeWarrior MIPS C/C++) is analyzed in Ghidra.
   - Each function is exported with its original R5900 disassembly and Ghidra decompiler output into `work/<ADDR>/prompt.md`.
2. **C Translation (`work/<ADDR>/candidate.c`):**
   - Each function is translated into C99/GNU C using `#include "ps2types.h"` and named `func_<ADDR>`.
   - Unknown callees are declared as `extern <ret> func_<ADDR>(...)` and globals as `extern <type> D_<ADDR>`.
3. **Compilation, Linking, and Scoring (`ps2tr/compiler.py`, `agent.py validate`):**
   - Each `candidate.c` is compiled with the ps2dev GCC for the Emotion Engine (`mips64r5900el-ps2-elf-gcc -march=r5900 -mabi=eabi -mlong32 -G0`, full flag list in `config.toml [compiler]`) across optimization levels (`-O1`, `-O2`, `-Os`). EABI is the original game's calling convention, so C and original MIPS call each other directly.
   - It is linked at its **exact original address** with GNU ld, with `func_XXXXXXXX` and `D_XXXXXXXX` symbols auto-resolved to their hex addresses (an assembled `.set` stub).
   - The resulting machine code is diffed against the original R5900 instructions and scored (`accept_score = 0.40` in `config.toml`).

---

## 2. Key Technical Pitfalls & Solutions

### A. `$gp`-Relative Small Data Accesses (`GP8`, `GP16`, `GP32`, `GPF32`)
- **Problem:** Metrowerks accesses small data/bss via `$gp` (`lw/sw ..., off($gp)`). Translating these as `extern u32 D_00123456_gp;` or `extern u32 D_00120C;` fails at link time because `SYM_RE` only resolves `func_XXXXXXXX` and `D_XXXXXXXX` (exact 8-hex-digit addresses).
- **Solution:** `include/ps2types.h` defines `ps2_gp` (the fixed game value `0x001F16F0` in the full build and difftest, the live `$28` register when one function is linked at its original address) and provides `GP8(off)`, `GP16(off)`, `GP32(off)`, and `GPF32(off)`. Always use these (or `(type *)(ps2_gp + off)`) whenever the disassembly accesses `off($gp)`.

### B. `-nostdlib` Math Intrinsics (`sqrtf`, `fabsf`)
- **Problem:** Linking with `-nostdlib` means there is no `libm`. Calls to `sqrtf()` or `fabsf()` emit undefined symbol errors at link time.
- **Solution:** `include/ps2types.h` provides `static inline` wrappers using single-precision COP1 instructions (`sqrt.s` and `abs.s`) and maps `sqrtf`, `__builtin_sqrtf`, `sqrt`, `SQRT`, `fabsf`, `__builtin_fabsf`, `fabs`, and `ABS` to them.

### C. 128-Bit Types (`u128` / `s128`)
- **Problem:** `struct { u64 lo; u64 hi; }` breaks zero-assignment idioms or loses 16-byte alignment, and the original code passes a 128-bit argument in ONE 128-bit GPR while GCC's EABI passes a 16-byte vector BY REFERENCE (a pointer in the next int register).
- **Solution:** `include/ps2types.h` defines `typedef u64 u128 __attribute__((vector_size(16), aligned(16)));` (and `s128`). Use `(u128){0, 0}` for 128-bit zero literals and `((const u128 *)p)` for 16-byte copies. Declare game parameters that only use the low 64 bits as `u64`; functions that really take a full 128-bit register argument stay naked (verbatim).

### D. 64-Bit Division/Modulo Helpers (`__moddi3`, `__udivdi3`, `__umoddi3`)
- **Problem:** Writing `return a / b;` or `return a % b;` inside the 64-bit division/modulo runtime helpers (`func_0011D738`, `func_0011DE00`, `func_0011E3D0`) makes the compiler emit a call to `__moddi3`/`__udivdi3`/`__umoddi3`, i.e. the helper calls a helper (itself, or libgcc's copy) instead of doing the work the way the game does.
- **Solution:** Implement them using 32-bit unsigned division (`divu` via `u32 / u32` and `u32 % u32`) and the `__clz_tab` lookup table.

### E. R5900-Specific Instructions & COP2/VU0 Vector Math
- **Problem:**
  1. C cannot express R5900 MMI/VU0/COP2 operations (`lqc2`, `sqc2`, `vadd`, `vmul*`, `vmadd*`, `vrsqrt`, `vclipw`, `vcallms`, ...), and Capstone's MIPS32r2 decoding of some of them is wrong; raw hex branch labels (`0x1d4b50:`) are not valid assembler labels.
  2. Inline VU0 `__asm__` translations sometimes preserve original stack offsets like `"sqc2 $vf9, 0x50(%2)"` against `&local_var`, overflowing the local stack buffer in C.
  3. GNU as for `-march=r5900` rejects `c.olt.s`/`c.ole.s` (the R5900 only has `c.lt.s`/`c.le.s`, which is what the game uses) and the three-operand `mfc0 rt, rd, sel` form.
- **Solution:**
  - Write `c.lt.s`/`c.le.s` and `mfc0 rt, $rd` in inline asm.
  - For `rsqrt.s` / `vrsqrt`, emit `1.0f / sqrtf(x)` in plain C.
  - For COP2/VU0 vector math, replace inline `"lqc2"`/`"v*"`/`"sqc2"` blocks with portable `f32` C loops or `ps2types.h` helpers (`ps2_vadd4`, `ps2_vmul_mat3x4_v4`, `ps2_vmul_mat4x4_v4`, `ps2_vcross_norm`), verifying stack temporaries don't inherit stale `$sp+offset` displacements.
  - For `plzcw`, use `ps2_plzcw()` in `ps2types.h` (`__builtin_clz`).
  - For `ei`/`di`/`sync.l`/`sync.p`, use `.word 0x42000038`, `.word 0x42000039`, `.word 0x0000000f`, `.word 0x0000040f`.
  - For `__attribute__((naked))` functions that cannot be expressed in plain C (such as VU0 `vcallms`, `cache`, or 64-bit `sd`/`ld` ABI thunks), emit `.set noreorder` with `.word 0xXXXXXXXX` for every original 32-bit instruction word instead of assembly mnemonics.

### F. Full Standalone Linking (`build_full_elf.py`)
- **Symbol Case Sensitivity:** The linker is case-sensitive (`func_00104ff0` $\neq$ `func_00104FF0`), whereas single-function linking via `_abs_syms` hid mismatches. Always use uppercase hex (`func_XXXXXXXX` / `D_XXXXXXXX`).
- **In-Place Patching vs. Full Link:** In-place patching (`rebuild_elf.py`) drops compiler-emitted `.rodata` (float literals, switch jump tables) and skips functions larger than CodeWarrior's original `.text` slot. `build_full_elf.py` compiles all functions to `.o` with `-ffunction-sections -fdata-sections`, links them with GNU ld at `0x00250000+`, places 8-byte jump trampolines (`j new_addr; nop`) at `0x00100008..0x001D7BB8` so `.data`/`.rodata` vtables still work, and updates `SetupHeap`'s `_end` (`0x0024B010`) in `_start` (`func_00100008`) past the end of the new segment (`0x00340000+`) so `malloc` does not overwrite compiled code.
- **GCC output fixes (`ps2tr/compiler.py`, applied to every build):**
  - *Float literals:* GCC's R5900 float format rounds decimal constants toward zero (`1.0804334124e-05f` -> `0x37354442`, the game has `0x37354443`). `ps2tr/gcc_src.py` rewrites every decimal float literal as an exact hex float before compiling. This alone fixed 55 functions whose results were one ULP off.
  - *16-byte stack frames:* GCC's EABI only keeps `$sp` 8-aligned, but the original code saves 128-bit registers with `sq`, which ignores the low four address bits: called from an 8-aligned C frame it overwrites the caller's stack (garbage return addresses, hangs). `ps2tr/gcc_stack.py` rounds every frame up to 16 bytes in GCC's assembly output (incoming stack-argument offsets move with it).
  - *Struct copies:* GCC emits `memcpy` calls; they are linked to the game's own `memcpy` (`0x001195E0`). libgcc is linked for 64-bit helpers such as `__clzdi2`.
- **PCSX2 Requires Section Headers:** PCSX2's host ELF loader consumes `SHF_ALLOC` sections, not only `PT_LOAD` program headers. A stripped output can report the correct entry point while leaving stale memory at `0x00100000`. The full builder therefore emits `.load*` sections plus `.shstrtab`; boot with `pcsx2-qt.exe -batch -elf work/SLUS_201.74.full` (not a positional disc-image argument).

---

### G. Proving behaviour: the interpreter oracle (lessons from RAC1-native)
- **Same idea as the RAC1-native port** (Ratchet & Clank, `docs/overview.md`, `docs/oracle.md`): run the original function and the translation in an R5900 interpreter (`ps2tr/r5900.py`) from the same state and require identical memory writes, return values and I/O. Byte similarity scores do not prove correctness; the oracle does.
- **Recorded states are not enough.** `difftest.py vary ADDR` derives new states from each recorded sample (mutating the RAM words and argument registers the original reads, guided by coverage of the original's instructions, with the function's own compare constants). It found a double dereference in `00131150` that passed every recorded sample.
- **Per-function MATCH does not prove the program.** `difftest.py tree ADDR` runs the whole C build (relinked at `0x0A000000` by `build_full_elf.py --image-only`) from ADDR's samples against the original, reports the first diverging call, and `--bisect` names the culprit by sending C functions back to original code (no relink, no emulator).
- **EE float rounding** (RAC1 ADR 11, PCSX2 defaults `FPU.Roundmode = 3`, `FPUDiv.Roundmode = 0`): add/sub/mul and the ACC/VU ops round toward zero with no denormals; DIV.S/SQRT.S/RSQRT.S round to nearest. An interpreter that computes in doubles must chop the *exact* sum (`add_rz`, TwoSum), not the double result. A one-ulp difference can hang a game (a Vendor's scale went negative in RAC1). Never let a compiler fuse `a*b+c` (`-ffp-contract=off`) or turn a divide into a reciprocal multiply.

## 3. Documentation & Future Renaming Standards

To prepare the codebase for future readability passes (renaming `func_XXXXXXXX` and `D_XXXXXXXX` to meaningful symbol names):
- Every `candidate.c` should include a concise block comment above `func_XXXXXXXX` describing:
  - What the function does.
  - Known original/library name if identified (e.g. `_vfprintf_r`, `sceCdSync`, `__udivdi3`).
  - Any non-obvious R5900/compiler workarounds used (e.g. `$gp` offsets, `.word` naked stubs).
- Structs and local variables should use descriptive names reflecting their inferred purpose.

---

## 4. Cross-Version & Cross-Game Symbol Porting (`sigmatch.py`)

`symbols/function_map.csv` and `symbols/data_map.csv` are indexed by address for `SLUS_201.74`. To reuse the 2,172 function names and global data symbols on **another region/version** (e.g. PAL `SLES`, JP `SLPS`) or **another PS2 game** (matching shared PS2 SDK / runtime libraries):

- **Portable signature database:** `symbols/function_signatures.json` (generated by `.venv\Scripts\python sigmatch.py build` via `ps2tr/signatures.py`).
- **Relocatable MIPS R5900 masking:** wildcards 26-bit `J`/`JAL` targets (`0xFC000000`), `$gp`-relative offsets (`0xFFFF0000`), and paired `lui+lo16` RAM pointers (`0x00100000..0x01FFFFFF`, including `lui + addu + lw` indexed arrays), while keeping hardware MMIO (`0x1000xxxx`/`0x1100xxxx`/`0x1200xxxx`/`0x7000xxxx`), float constants (`0x3F800000`, etc.), and PC-relative branches exact.
- **4-stage matching pipeline (`sigmatch.py match <target.elf>`):**
  1. `exact_unique` — 1-to-1 match by relocatable `sig_hash`.
  2. `exact_callgraph` / `callgraph_fuzzy` — iterative call-graph propagation to disambiguate tiny/colliding wrappers and slightly edited callees.
  3. `fuzzy_opcode` / `fuzzy_masked` — register-agnostic `opcode_hash` and masked-sequence similarity fallback.
  4. **Global data porting** — majority-vote mapping of `$gp` offsets and `lui+lo16` addresses back to `data_map.csv`.
- **Works with or without Ghidra:** accepts `--functions-csv`, or auto-discovers functions straight from the target ELF (`e_entry`, `.symtab`, `jal` targets, and stack prologues).
- **Exports:** `function_map.csv`, `data_map.csv`, `ps2recomp_stubs.toml` (`name@0xADDR` + `[symbols]`), `ghidra_symbols.csv`, and `match_report.json`.
- **Verification:** `.venv\Scripts\python sigmatch.py self-test --mutate 25` and `tests/unit/test_signatures.py`.
