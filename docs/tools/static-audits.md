# Static ABI & Invariant Auditors (`proto_lint.py`, `sigscan.py`, `tools/audit/*`)

These six offline static analysis tools guard the entire 2,172-function codebase against recurring PS2 R5900 / Metrowerks-to-GCC porting bugs. They require **no PCSX2** and run in seconds.

---

## 1. `tools/proto_lint.py`
**What it checks:** Compares every `extern ... func_XXXXXXXX(...)` prototype across all `src/**/*.c` files against the callee's actual definition.

**Why it matters on R5900 EABI:** EABI assigns integer/pointer arguments to `$a0-$a3, $t0-$t3` and float arguments to `$f12-$f19` **independently**. If a caller declares a float parameter as `s32` (or omits an argument), the callee reads garbage from the wrong register bank.

```powershell
.venv/Scripts/python tools/proto_lint.py
.venv/Scripts/python tools/proto_lint.py --quiet       # summary counts only
.venv/Scripts/python tools/proto_lint.py --json        # writes work/proto_lint.json
```
- **Output categories:**
  - `KINDS`: int/float argument counts differ between declaration and definition (high severity).
  - `RET`: declared return kind (`V` void / `I` int / `F` float) differs.
- **CI gate:** `tests/integration/test_abi_and_invariants.py` asserts `KINDS <= 42` (pre-existing callback address-of entries).

---

## 2. `tools/sigscan.py`
**What it checks:** Performs register liveness analysis directly on the **original retail R5900 machine code** to recover the true `(n_int_args, n_float_args)` of every function, then flags any C definition or caller prototype that declares **fewer** integer or float parameters than the original function actually reads.

```powershell
.venv/Scripts/python tools/sigscan.py
```
- **Output:** Writes `work/sigscan.json` (`{ADDR: {"ni": int, "nf": int}}`) and prints a report of under-declared definitions and prototypes.
- **Note:** Declaring *more* trailing args than used is harmless in EABI; declaring *fewer* is a real bug.

---

## 3. `tools/audit/selfloop_scan.py`
**What it checks:** Disassembles all compiled object files in `work/obj/*.o` and flags any branch-to-self (`b . ; nop`, `n=2`) or tight load-free loop (`n <= 16`).

**Why it matters:** Without `volatile`, GCC hoists a hardware/DMA/flag load out of `while (*flag) {}` and turns it into an infinite `b .` loop that hangs the game.

```powershell
.venv/Scripts/python tools/audit/selfloop_scan.py [work/obj]
```
- **Expected baseline:** Only `00112630` has an intentional original `n=2` self-loop. Any other `n=2` hit is a bug — mark the polled pointer/global `volatile`.
- **Prerequisite:** Run `tools/build_full_elf.py` first so `work/obj/*.o` is up to date.

---

## 4. `tools/audit/gp_ptr_audit.py`
**What it checks:** Cross-checks `$gp`-relative globals (`D_0000XXXX`) in `src/**/*.c` against the original function's R5900 instructions:
- Flags `extern T D_0000XXXX[]` (declared as an array/address) when the original asm only does `lw r, X($gp)` (meaning the `$gp` slot holds a **pointer** to an array, not the array itself!).
- Flags `extern T *D_0000XXXX;` (declared as a pointer) when the original asm only does `addiu r, $gp, X` (meaning it really is an array/struct in `.sdata`).

```powershell
.venv/Scripts/python tools/audit/gp_ptr_audit.py
.venv/Scripts/python tools/audit/gp_ptr_audit.py 00131E30 001A5B00
```
- **Expected result:** `0 functions flagged`.

---

## 5. `tools/audit/struct_comment_audit.py`
**What it checks:** Parses local/file `struct` definitions containing field offset comments (`/* +0xNN */`), appends `_Static_assert(__builtin_offsetof(struct S, f) == 0xNN)`, and compiles them with `ps2dev` GCC `-fsyntax-only`.

**Why it matters:** A wrong padding field in a struct causes silent stride/offset corruption (for example, commenting `/* +0x20 */` while GCC places the field at `+0x14`).

```powershell
.venv/Scripts/python tools/audit/struct_comment_audit.py
.venv/Scripts/python tools/audit/struct_comment_audit.py 001A5B00
.venv/Scripts/python tools/audit/struct_comment_audit.py --rel   # check relative offsets (stack structs)
```

---

## 6. `tools/audit/audit_callsave.py`
**What it checks:** Scans every `__attribute__((naked))` function for `jal <C_callee>` sites where the naked caller reads a caller-saved register (`$t0-$t9`, `$a0-$a3`, `$f1-$f19`) *after* the call without reloading it — relying on the fact that the original Metrowerks callee happened not to clobber it, whereas GCC's compiled C callee is legally allowed to clobber it.

```powershell
.venv/Scripts/python tools/audit/audit_callsave.py
.venv/Scripts/python tools/audit/audit_callsave.py 0015CCB0
```
- **How to fix hits:** Either reload the register in the naked caller (or save/restore it around the call), or translate the naked caller to plain C.
