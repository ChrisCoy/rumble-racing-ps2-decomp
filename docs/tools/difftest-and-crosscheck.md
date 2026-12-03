# Differential Testing & Oracle Verification (`difftest.py`, `crosscheck.py`)

Machine-code similarity scores do **not** prove correctness. The ground-truth proof in this repository is the **offline R5900 + VU0 + IPU/DMA differential testing oracle** (`tools/difftest.py`).

---

## 1. `tools/difftest.py`

Runs the original retail R5900 function and the GCC-compiled C function from the **exact same machine state** (all 32 128-bit GPRs, HI/LO/HI1/LO1/SA, 32 FPRs + ACC + FCR, 32 VU0 VF + 16 VI + Q/P/R/I + VU0 micro-memory, 32 MB RAM, 16 KB Scratchpad, IPU/DMA channels) and requires identical:
- Return registers (`$v0`, `$v1`, `$f0`)
- Callee-saved registers (`$s0-$s7`, `$fp`, `$sp`, `$ra`, `$f20-$f31`)
- Every RAM / Scratchpad byte written (outside the callee's own stack frame)
- Ordered list of hardware MMIO writes and PS2 syscalls

### Interpreter Backends
- **Default (fast C++):** `ps2tr/r5900_fast.cpp` + `ps2tr/ipu_native.h` (auto-compiled with `g++` into `ps2tr/r5900_fast.dll`; 50–200× faster than Python).
- **Pure Python reference:** Set `PS2TR_PY_ONLY=1` in the environment.
- **C++ core + Python IPU:** Set `PS2TR_IPU_PY=1` in the environment.

### Subcommands & Workflows

#### A. `replay` / `replayall` — Single-Function Proof (Recorded States)
Links the single C function at `0x0B000000` while all callees remain **original MIPS code**, so any mismatch is guaranteed to be inside the function under test.
```powershell
.venv/Scripts/python tools/difftest.py replay 0012B190
.venv/Scripts/python tools/difftest.py replay 0012B190 --show 20          # show first 20 diverging bytes/regs
.venv/Scripts/python tools/difftest.py replay 0012B190 --src custom.c     # test an alternate C file
.venv/Scripts/python tools/difftest.py replayall --jobs 4 --changed       # re-check modified functions
```

#### B. `vary` / `varyall` — Coverage-Guided Input Mutation
Recorded gameplay samples rarely cover every branch. `vary` derives new inputs from recorded samples by mutating argument registers and RAM words read by the original function, guided by instruction coverage and seeded with the function's own compare constants.
```powershell
.venv/Scripts/python tools/difftest.py vary 0012B190
.venv/Scripts/python tools/difftest.py vary 0012B190 --focus s000:c012 --show 20
.venv/Scripts/python tools/difftest.py varyall --jobs 4 --changed
```
- **LLM rule:** A `vary` MISMATCH is a **real bug** (e.g. missing branch, double dereference, wrong sign extension, wrong float rounding). Reproduce with `--focus SAMPLE:CASE --show 20` and fix it.

#### C. `tree` — Whole-C Call-Tree Verification & Automatic Bisection
When every function passes `replay` alone but the full ELF misbehaves (e.g. caller/callee ABI mismatch, missing return value in `$v0`, clobbered register, unaligned buffer passed to `lqc2`), `tree` runs the **entire compiled C build** (linked at `0x0A000000` via `build_full_elf.py --image-only`) against the original binary from a top-level caller's sample:
```powershell
# Compare whole C call tree from caller 001CB1B0 against original
.venv/Scripts/python tools/difftest.py tree 001CB1B0

# Automatically bisect which C function breaks the tree (no relink, no PCSX2!)
.venv/Scripts/python tools/difftest.py tree 001CB1B0 --bisect
```
`--bisect` selectively routes subsets of C functions back to original MIPS inside the interpreter until it names the exact culprit function.

#### D. `record` & `status` — Recording Samples from PCSX2
```powershell
.venv/Scripts/python tools/difftest.py status
.venv/Scripts/python tools/difftest.py record 0012B190,0012B3A0 --samples 5 --seconds 60
```
Samples are saved to `work/difftest/<ADDR>/sNNN.json` + `.npz` (gitignored).

### Common Mismatch Causes (Checklist for LLMs)
1. **EE float rounding:** Add/sub/mul/madd chop toward zero (no denormals); `div.s`/`sqrt.s`/`rsqrt.s` round to nearest. Never rewrite `x / y` as `x * (1.0f / y)`.
2. **Extra or missing memory loads:** One C dereference per asm load; watch for `volatile` on hardware/DMA polling loops.
3. **EABI prototype mismatch:** Int/pointer args use `$a0-$a3,$t0-$t3`; float args use `$f12-$f19` independently. Run `tools/proto_lint.py`.
4. **16-byte alignment:** Buffers read by `lqc2`/`lq` must be `__attribute__((aligned(16)))`.
5. **Hidden `$v0` return:** Check whether callers read `$v0` even if Ghidra guessed `void`.

---

## 2. `tools/crosscheck.py`

Cross-checks the C++ fast interpreter (`ps2tr/r5900_fast.cpp` + `ps2tr/ipu_native.h`) against the pure-Python reference interpreter (`ps2tr/r5900.py`, `vu0.py`, `ipu.py`) on a random or explicit set of functions and requires byte-identical `difftest.py` outputs (with timings stripped).

```powershell
# 12 random functions (replay + vary), C++ vs pure Python
.venv/Scripts/python tools/crosscheck.py

# Larger seeded sweep with parallel workers
.venv/Scripts/python tools/crosscheck.py --n 40 --seed 7 --jobs 4

# Test native IPU vs Python IPU only (C++ core on both)
.venv/Scripts/python tools/crosscheck.py --funcs 00104188,00107870 --ref ipu_py
```
- **When to run:** Mandatory after any change to `ps2tr/r5900*.py`, `ps2tr/r5900_fast.cpp`, `ps2tr/vu0.py`, `ps2tr/ipu.py`, or `ps2tr/ipu_native.h`.
