# PS2 EE R5900 / VU0 / IPU Interpreter (`ps2tr/r5900*.py`, `vu0.py`, `ipu.py`, `r5900_fast.cpp`)

The core verification engine of this repository is a **standalone, bit-exact PlayStation 2 Emotion Engine (EE) interpreter** written from scratch using **PCSX2's own hardware semantics** (`VUops.cpp`, FPU/VU0 rounding, pipeline hazards, and EE User's Manual IPU/DMA specifications).

It exists in **two lockstep implementations** — a readable pure-Python reference and an auto-compiled C++ fast backend (~50–200× faster) — kept 100% bit-exact against each other by `tools/crosscheck.py`.

---

## 1. Architecture & Files

| Layer | Pure-Python Reference | C++ Fast Backend (`ctypes`) |
|---|---|---|
| **R5900 EE Core + MMI + COP1 FPU** | `ps2tr/r5900.py` | `ps2tr/r5900_fast.cpp` + `ps2tr/r5900_fast.py` |
| **VU0 (COP2 Macro + Micro `vcallms`)** | `ps2tr/vu0.py` | `ps2tr/r5900_fast.cpp` |
| **IPU (MPEG-2) + DMA Ch 3/4/8/9** | `ps2tr/ipu.py` + `ps2tr/mpeg_tables.py` | `ps2tr/ipu_native.h` + `ps2tr/ipu_tables.h` |

### Auto-Compilation of the C++ Backend
`ps2tr/r5900_fast.py` automatically compiles `ps2tr/r5900_fast.cpp` (with `g++ -O3 -shared`) into `ps2tr/r5900_fast.dll` (Windows) or `ps2tr/r5900_fast.so` (Linux/macOS) whenever any of `r5900_fast.cpp`, `ipu_native.h`, or `ipu_tables.h` is newer than the compiled library. If no C++ compiler is installed, it gracefully falls back to the pure-Python reference.

### Selecting Backends via Environment Variables
| Env Variable | Effect |
|---|---|
| *(default)* | C++ fast core + C++ native IPU (`r5900_fast.dll` + `ipu_native.h`) |
| `PS2TR_IPU_PY=1` | C++ fast core + pure-Python IPU (`ipu.py` called back on IPU register accesses) |
| `PS2TR_PY_ONLY=1` | 100% pure-Python reference interpreter (`r5900.py` + `vu0.py` + `ipu.py`) |

---

## 2. Hardware Fidelity (PCSX2-Derived Semantics)

### A. R5900 CPU & 128-Bit MMI (`r5900.py` / `r5900_fast.cpp`)
- Full MIPS III 64-bit integer instruction set + R5900 dual multiply/divide pipelines (`mult`/`mult1`, `div`/`div1`, `madd`/`madd1`, `hi`/`lo`/`hi1`/`lo1`/`sa`).
- Full 128-bit GPRs and R5900 **MMI** instruction set: `lq`/`sq` (16-byte aligned), `padd*`/`psub*`, `por`/`pand`/`pxor`/`pnor`, `pcpyld`/`pcpyud`/`pcpyh`, `pext*`/`ppac*`, `pmulth`/`pmfhl`/`pmthl`/`pdiv*`, `plzcw`, `prot3w`, etc.
- Side-effect recording for differential testing:
  - Every written RAM/Scratchpad address (final byte contents compared outside callee's stack frame).
  - Ordered log of hardware MMIO writes (`0x10000000..0x14000000`) and PS2 `syscall` invocations.
  - Execution terminates cleanly when PC reaches `RET_MAGIC` (`0x0FFFFFF0`, placed in `$ra` at entry) or raises `Budget` / `Unsupported`.

### B. COP1 Single-Precision FPU (EE Quirks)
Matches PCSX2's default EE FPU semantics (`FPU.Roundmode = 3`, `FPUDiv.Roundmode = 0`):
- **No NaN, Inf, or denormals:** Exponent `0` reads as signed zero (`±0.0`); exponent `255` is treated as a normal large float; overflow clamps to `±FLT_MAX` (`0x7F7FFFFF` / `0xFF7FFFFF`); underflow flushes to signed zero.
- **Exact round-toward-zero (`add_rz`):** `add.s`, `sub.s`, `mul.s`, `madd.s`, `msub.s`, and `ACC` operations chop the *exact* real sum toward zero (using TwoSum in Python/C++, not naive double-to-float casting).
- **Round-to-nearest for divide/root:** `div.s` and `sqrt.s` round to nearest; `rsqrt.s` chops `sqrt` first.
- **Sign-magnitude `max.s`/`min.s`:** Exact PCSX2 `fp_max`/`fp_min` on raw 32-bit IEEE sign-magnitude words.

### C. VU0 — COP2 Macro Mode & Micro Mode (`vu0.py` / `r5900_fast.cpp`)
- **State:** 32 `VF` 4-lane float registers (`VF0 = {0, 0, 0, 1}` immutable), 16 `VI` 16-bit integer registers + control registers (`vi[16..31]`: Status, MAC, Clip, R, I, Q, CMSAR0), `ACC`, 4 KB VU0 micro memory (`0x11000000`), and 4 KB VU0 data memory (`0x11004000`).
- **VU0 FP rules:** All VU0 FP arithmetic chops toward zero, flushes denormals to zero, and clamps overflow to `±0x7F7FFFFF`. `VMAX`/`VMINI`/`VABS`/`VITOF`/`VFTOI` do **not** touch MAC or Status flags (`floatToInt<sc>` saturates `>= 2^31` to `INT32_MIN`/`INT32_MAX`). `VDIV`/`VSQRT`/`VRSQRT` update `Q` and Status `D`/`I` flags with `±0x7F7FFFFF` on divide-by-zero.
- **Macro mode (COP2):** Synchronous FMAC/CLIP/FDIV results and flags matching PCSX2 `VUops.cpp`.
- **Micro mode (`vcallms`):** Cycle-accurate pipeline model:
  - 4-cycle **FMAC** pipeline (RAW VF stalls + 4-cycle MAC/Status/Clip flag latency).
  - 7/7/13-cycle **FDIV** pipeline (`Q` + `D`/`I` latency + `WAITQ`/`FDIV` stalls).
  - 1-cycle **`VI_BACKUP`** integer branch hazard.
  - Upper-instruction-wins write-conflict resolution.
  - 4 KB data memory wrap (`& 0xFF`) and 4 KB micro PC wrap (`& 0x1FF`).

### D. IPU (MPEG-2 Decoder) & DMA Channels (`ipu.py` / `ipu_native.h`)
Models Sony's EE IPU hardware so `libmpeg` (PS2 SDK 2.1) executes its real bitstream-parsing and motion-compensation paths deterministically offline:
- **Registers:** `IPU_CMD` (`0x10002000`), `IPU_CTRL` (`0x10002010`), `IPU_BP` (`0x10002020`), `IPU_TOP` (`0x10002030`), `IPU_OUT` (`0x10007000`), `IPU_IN` (`0x10007010`).
- **Commands:** `BCLR` (0), `BDEC` (2), `VDEC` (3), `FDEC` (4), `SETIQ` (5), `SETVQ` (6), `CSC` (7), `SETTH` (9), backed by ISO/IEC 13818-2 Annex B VLC/DCT tables (`mpeg_tables.py` / `ipu_tables.h`).
- **DMA Channels:** Channel 3 (`fromIPU`, `0x1000B000`), Channel 4 (`toIPU`, `0x1000B400`), Channel 8 (`fromSPR`, `0x1000D000`), Channel 9 (`toSPR`, `0x1000D400`), and `D_STAT` (`0x1000E010`).
- **Capture-state reconstruction:** Rebuilds buffered IPU input qwords from `D4_MADR` + `FP`/`IFC` and verifies alignment against `IPU_TOP`.

---

## 3. Advanced Instrumentation Modes

Both the Python and C++ backends natively support four instrumentation modes used by `tools/difftest.py` and `tests/oracle.py`:
1. **Standard execution (`Memory`):** Flat 32 MB EE RAM + 16 KB Scratchpad + dirty-write tracking for `difftest.py replay`.
2. **Read/Write + Coverage tracking (`TrackMemory`):** Records every memory read `(addr, width, mine)` and executed PC set for `difftest.py vary` coverage-guided fuzzing and `tests/run_tests.py --coverage-report`.
3. **Call-tree interception (`_Tracer`):** Hooks every function entry/exit PC to trace C-vs-original call trees and selectively route functions back to original MIPS during `difftest.py tree --bisect` without relinking.
4. **Live page-fault fetch (`Memory.fetch`):** Pulls untouched 4 KB RAM pages on demand from live PCSX2 over TCP during `tools/difftest.py record` and `tools/campaign.py`.

---

## 4. Modifying & Verifying the Interpreter (Rules for LLMs)

If you ever add an instruction or fix a hardware quirk in the interpreter:
1. **Update the pure-Python reference first** (`ps2tr/r5900.py`, `ps2tr/vu0.py`, or `ps2tr/ipu.py`).
2. **Port the exact same logic** to the C++ fast backend (`ps2tr/r5900_fast.cpp` or `ps2tr/ipu_native.h`).
3. **Run `tools/crosscheck.py`** to prove 100% bit-exact equivalence between C++ and Python:
   ```powershell
   .venv/Scripts/python tools/crosscheck.py --n 25 --jobs 4
   # For IPU changes:
   .venv/Scripts/python tools/crosscheck.py --ipu --ref ipu_py --n 15
   ```
4. **Run the offline test suite** (`tests/run_tests.py`) to verify zero regressions across R5900, VU0, and IPU tests.
