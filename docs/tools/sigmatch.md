# Cross-Version & Cross-Game Symbol Porting (`sigmatch.py`)

`symbols/function_map.csv` and `symbols/data_map.csv` are indexed by fixed EE RAM addresses for `SLUS_201.74` (USA). `tools/sigmatch.py` (backed by `ps2tr/signatures.py`) decouples those 2,172 function names and global data symbols from fixed addresses so they can be ported to:
- **Another region or revision** of the same game (e.g. PAL `SLES`, JP `SLPS`, Greatest Hits).
- **Another PS2 game** (matching shared PS2 SDK / `libgraph` / `libdma` / `libcdvd` / `libc` / `libgcc` runtime functions via `--sdk-only`).

---

## How Relocatable MIPS R5900 Masking Works

When a PS2 binary is re-linked for another region or game, addresses move while logic stays identical. `ps2tr/signatures.py` masks only address-dependent bits of each 32-bit R5900 instruction:

| Instruction Pattern | Masking Rule |
|---|---|
| `J` / `JAL` (26-bit target) | Wildcards low 26 bits (`0xFC000000`), preserving opcode. |
| `$gp`-relative (`lw/sw/addiu ..., off($gp)`) | Wildcards 16-bit offset (`0xFFFF0000`), preserving opcode and registers. |
| Paired `lui + lo16` RAM pointers (`0x00100000..0x01FFFFFF`, incl. `lui + addu + lw` indexed arrays) | Wildcards the 16-bit immediate in both `lui` and its paired low-16 instruction. |
| Hardware MMIO (`0x1000xxxx`, `0x1100xxxx`, `0x1200xxxx`, `0x7000xxxx`) | **Kept exact** (hardware addresses never relocate). |
| Float constants (`0x3F800000`, etc.) & PC-relative branches (`beq`, `bne`, `bgez`, ...) | **Kept exact** (strong discriminators). |

---

## 4-Stage Matching Pipeline

1. **`exact_unique`:** 1-to-1 match by relocatable `sig_hash` (SHA-256 of masked words + masks).
2. **`exact_callgraph` / `callgraph_fuzzy`:** Iterative call-graph propagation using already-matched callers/callees and call-site order to disambiguate tiny or colliding wrappers (e.g. 2-instruction stubs).
3. **`fuzzy_opcode` / `fuzzy_masked`:** Register-agnostic `opcode_hash` and masked-sequence similarity fallback (`--min-fuzzy`, default `0.85`) for functions slightly modified across builds or compiler versions.
4. **Global data porting:** Majority-vote mapping of `$gp` offsets and `lui+lo16` RAM addresses across matched functions back to `symbols/data_map.csv`.

---

## CLI Subcommands

### 1. `build` — Refresh the Signature Database
```powershell
.venv/Scripts/python tools/sigmatch.py build
.venv/Scripts/python tools/sigmatch.py build --output symbols/function_signatures.json --elf path/to/SLUS_201.74
```

### 2. `match` — Port Symbols to a Target PS2 ELF
Works **with or without** a Ghidra function CSV — if `--functions-csv` is omitted, `sigmatch.py` auto-discovers functions directly from the target ELF (`e_entry`, `.symtab`, `jal` targets, and stack prologues).
```powershell
# Port all symbols to another region/revision
.venv/Scripts/python tools/sigmatch.py match path/to/SLES_501.34 --out-dir work/port_sles

# Port only PS2 SDK & runtime functions to a different PS2 game
.venv/Scripts/python tools/sigmatch.py match path/to/OTHER_GAME.ELF --sdk-only --out-dir work/port_sdk

# With an explicit Ghidra CSV and custom formats
.venv/Scripts/python tools/sigmatch.py match path/to/TARGET.ELF --functions-csv target_funcs.csv --formats csv,toml,ghidra,json --min-fuzzy 0.85 --out-dir work/port_out
```

#### Generated Exports (`--out-dir`)
| File | Consumer |
|---|---|
| `function_map.csv` | `ps2tr` / `tools/readable.py` (`original,address,size,ghidra_name,readable,confidence,status,module,path,notes`) |
| `data_map.csv` | `ps2tr` global data symbol map (`D_XXXXXXXX -> readable_name`) |
| `ps2recomp_stubs.toml` | `PS2Recomp` TOML config (`name@0xADDR` entries + `[symbols]` table) |
| `ghidra_symbols.csv` | Ghidra import (`Name,Start,End,Size,Tier,Score,Module`) |
| `match_report.json` | Machine-readable match statistics, per-tier breakdown, and unmatched list |

### 3. `inspect` — Inspect a Function's Signature
```powershell
.venv/Scripts/python tools/sigmatch.py inspect sceGsResetGraph
.venv/Scripts/python tools/sigmatch.py inspect 001000C0
```
Prints size, module/path, `sig_hash`, `opcode_hash`, uniqueness, wildcard count, callees, and masked instruction words.

### 4. `self-test` — Relocation & Mutation Self-Test
Creates a synthetic relocated copy of the reference ELF (shifted code addresses, shifted `$gp` offsets, shifted `lui+lo16` pointers, plus optional random instruction mutations) and verifies matching precision and recall:
```powershell
.venv/Scripts/python tools/sigmatch.py self-test
.venv/Scripts/python tools/sigmatch.py self-test --mutate 25
```
