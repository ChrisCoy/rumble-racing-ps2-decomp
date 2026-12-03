# Building & Packaging (`build_full_elf.py`, `build_iso.py`, `inject_mod.py`)

This guide documents the full compilation, linking, ISO packaging, and mod-injection pipeline for the translated PS2 C codebase.

---

## 1. `tools/build_full_elf.py`

Compiles all 2,172 C sources under `src/` into R5900 EABI object files, links them into a single relocated code/data segment at `0x00250000+`, installs 8-byte jump trampolines at every original function entry point (`0x00100008..0x001D7BB8`), patches `_sbrk` / `SetupHeap` past the end of the new segment, and emits a PCSX2-bootable ELF (`work/SLUS_201.74.full`).

### Why Full Linking Instead of In-Place Patching?
- CodeWarrior's original `.text` slots are often smaller than GCC's output.
- Compiler-emitted `.rodata` (float constants, switch jump tables) needs a real linked address.
- Placing 8-byte trampolines (`j new_addr; nop`) at original entry addresses keeps every `.data`/`.rodata` vtable and function pointer valid without patching data tables.

### Automatic GCC Fixes Applied (`ps2tr/compiler.py`)
Every compilation automatically runs three passes:
1. **Readable-name canonicalization (`ps2tr/names.py`):** Maps human-readable identifiers (`symbols/function_map.csv`, `symbols/data_map.csv`) back to `func_XXXXXXXX` and `D_XXXXXXXX` right before GCC, so symbol resolution is 100% deterministic.
2. **Exact hex float literals (`ps2tr/gcc_src.py`):** Rewrites decimal float constants (`1.0804334124e-05f`) to exact IEEE-754 hex floats (`0x1.6a8886p-17f`) because `ps2dev` GCC's R5900 backend rounds decimal literals toward zero (1 ULP low).
3. **16-byte stack alignment & frame parity (`ps2tr/gcc_stack.py`):** Rounds every GCC stack frame up to a 16-byte multiple (and up to the original function's frame size when `frame_parity = true`) so original code using 128-bit `sq` never corrupts the caller's stack.

### CLI Usage & Flags
```powershell
# Standard full build -> work/SLUS_201.74.full
.venv/Scripts/python tools/build_full_elf.py

# Custom output filename under work/
.venv/Scripts/python tools/build_full_elf.py --output SLUS_201.74.test

# Translate ONLY a specific subset of addresses (all others stay original MIPS)
.venv/Scripts/python tools/build_full_elf.py --only-file subset.txt

# Build a relocated interpreter image for `tools/difftest.py tree`
.venv/Scripts/python tools/build_full_elf.py --base 0x0A000000 --image-only work/tree/img
```

| Flag | Description |
|---|---|
| `--output NAME` | Write output ELF to `work/<NAME>` instead of `work/SLUS_201.74.full`. |
| `--only-file PATH` | Comma/whitespace-separated hex addresses; only these are replaced with C. |
| `--accepted-only` | Replace only functions marked `accepted` in `memory/state.json` (legacy). |
| `--include ADDR,...` | Extra addresses to include alongside `--accepted-only`. |
| `--base 0xHEX` | Link address for C objects (non-`0x00250000` requires `--image-only`). |
| `--image-only PATH` | Emit `PATH.json` + `PATH.segN` for the offline interpreter (`difftest.py tree`). |

### Key Outputs & Details
- **Incremental cache:** Object files are cached in `work/obj/<ADDR>.o` and recompiled only when the `.c` file, headers, `symbols/*_map.csv`, or `ps2tr/compiler.py` is newer.
- **Per-function optimization:** Read from `symbols/opt_levels.json` (default `-O1`; `-O0` is normalized to `-O2`).
- **PCSX2 requirement:** Always boot the ELF with `-elf`:
  ```powershell
  pcsx2-qt -batch -elf work/SLUS_201.74.full
  ```
  `build_full_elf.py` emits `SHF_ALLOC` section headers (`.load*` + `.shstrtab`) because PCSX2's host ELF loader ignores `PT_LOAD`-only stripped ELFs.

### Common Errors & Fixes
- **`COMPILE FAIL`:** Inspect the printed GCC error; usually a missing prototype, wrong header include, or invalid inline asm constraint.
- **Undefined `func_xxxxxxxx` (lowercase):** Linker symbols are case-sensitive; always use uppercase 8-digit hex (`func_XXXXXXXX` / `D_XXXXXXXX`).
- **`dmult`/`ddiv`/`lld`/`scd` warning:** These MIPS64 instructions do not exist on R5900; avoid 64-bit multiply/divide patterns that bypass `libgcc`.

---

## 2. `tools/build_iso.py`

Packages `work/SLUS_201.74.full` into a standalone bootable PS2 ISO (`work/RumbleRacing_recomp.iso`) that runs directly in PCSX2 or on PS2 hardware/OPL without needing `-elf`.

### How It Works
1. Runs `tools/build_full_elf.py` (unless `--no-build` is passed).
2. Extracts all 2048-byte user-data sectors from the retail Mode2/Form1 `.bin` disc image (`config.toml [pcsx2].disc`), preserving every original asset (`DATA/*`, `MODULES/*`, `GLBLDATA.PS2`, `SYSTEM.CNF`) at its exact original LBA.
3. Appends `SLUS_201.74.full` at the end of the ISO (+ 150 lead-out sectors).
4. Patches only the ISO-9660 Primary Volume Descriptor (`volume_space_size`) and root directory entry for `SLUS_201.74;1` (extent LBA + size, both LE and BE).
5. Reads `SLUS_201.74;1` back through the ISO-9660 filesystem and verifies its SHA-256 matches the built ELF.

### CLI Usage
```powershell
# Full build + ISO packaging
.venv/Scripts/python tools/build_iso.py

# Reuse existing ELF and specify custom paths
.venv/Scripts/python tools/build_iso.py --no-build --elf work/SLUS_201.74.full --orig-bin "path/to/Rumble Racing (USA).bin" --output work/RumbleRacing_recomp.iso
```

---

## 3. `mods/debug_sandbox/inject_mod.py`

Compiles `mods/debug_sandbox/debug_mod.c` to isolated high EE RAM (`0x01F40000`) and patches 7 single-instruction `JAL` hook sites into an ELF without modifying `src/` or the input ELF. Automatically follows entry jump trampolines (`j 0x002XXXXX`), so it works identically on both the retail ELF and `work/SLUS_201.74.full`.

```powershell
# Inject into retail ELF -> work/SLUS_201.74.modded
.venv/Scripts/python mods/debug_sandbox/inject_mod.py

# Inject into compiled C ELF -> work/SLUS_201.74.full.modded
.venv/Scripts/python mods/debug_sandbox/inject_mod.py --input work/SLUS_201.74.full --output work/SLUS_201.74.full.modded
```
