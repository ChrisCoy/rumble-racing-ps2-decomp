# Rumble Racing (SLUS_201.74) Unit, Integration & A/B Test Suite

Comprehensive regression & behavioral safety net covering **100% of all 2,172 functions** in
`SLUS_201.74` (`407` naked ASM + `71` inline ASM + `1,694` pure C), guarding every subtle behavior,
edge case, ABI contract, and multi-frame physics/render invariant before and during the
porting of the remaining ASM (`__attribute__((naked))` and inline `__asm__`) functions to C.

## Quick Commands

```powershell
# Run the ENTIRE offline unit + integration test suite (all 2,172/2,172 functions, no PCSX2 required)
.\.venv\Scripts\python tests/run_tests.py

# Unit tests only (with per-function original instruction coverage table)
.\.venv\Scripts\python tests/run_tests.py --suite unit --coverage-report

# Integration tests only (whole-C call trees, 32 MB savestate lockstep, ABI/invariants)
.\.venv\Scripts\python tests/run_tests.py --suite integration

# Run a single module or filter by test name
.\.venv\Scripts\python tests/run_tests.py --module test_vu0_vector_matrix --coverage-report
.\.venv\Scripts\python tests/run_tests.py --pattern "*memcpy*"

# Write a structured JSON report (always includes full per-function coverage)
.\.venv\Scripts\python tests/run_tests.py --json work/test_report.json

# Run the live PCSX2 53-test Sandbox & Trainer A/B suite (Original vs Full-C)
.\.venv\Scripts\python tests/sandbox/run_sandbox_tests.py --shots
```

## Architecture

### 1. Offline Bit-Exact Oracle (`tests/oracle.py`)
Runs the original MIPS ELF (`SLUS_201.74`) side-by-side against compiled `work/<ADDR>/candidate.c`
(or the full 2,172-function compiled image `work/tree/img`) using the C++ fast R5900/VU0/IPU
interpreter (`ps2tr/r5900_fast.dll`), with persistent disk build caching (`work/.oracle_build_cache/`)
and zero-copy C++ `FastContext` replay (`assertSampleFastMatch` / `assertMutatedFastMatch`).

Every oracle assertion verifies:
- Exact return value (`$v0` 32/64-bit, `$f0` bit-exact float, plus explicit `$v0` preservation checks where callers rely on it)
- All callee-saved GPRs (`$s0-$s7`, `$gp`, `$sp`, `$fp`) and FPRs (`$f20-$f30`)
- Every single byte written to 32 MB RAM and 16 KB Scratchpad, plus `0xA5` canary guard bands around test buffers
- VU0 data memory (`0x11004000..0x11004FFF`), ordered hardware I/O writes, EE syscalls, and IPU/DMA model state
- Anti-vacuity `must_reach` PC assertions proving that the original execution actually reached the targeted branch

### 2. Unit & Edge-Case Tests (`tests/unit/` — 18 Modules, All 2,172/2,172 Functions)
| Module | Scope & Highlighted Edge Cases |
| :--- | :--- |
| `test_libc_memory_string.py` | `memcpy`, `memcmp`, `memchr`, `strlen`, `strcmp`, `strcat`, `strncpy` across all 0..15 alignments, boundary lengths 0..255, high-bit (`0x80..0xFF`) signed-vs-unsigned comparisons, embedded NULs, `c > 255`, exact-N vs padded `strncpy`; `sbrk` OOM; `00117E28` `_free_r`; `00120E60` heap alloc; `00123ED0` LZ overlapping back-copy regression |
| `test_math_softfloat_int64.py` | Unsampled `ftoi` (all 5 rounding/overflow branches), `isinf_d` (`+-Inf` vs `qNaN`/`sNaN`), `copysignf` (`+-0`, `NaN`), unsampled `_ulp` (all 4 normal/subnormal exponent regimes), unsampled `_ratio` (Bigint car-select regression), `__muldi3`/`__divdi3`/`__moddi3`/`__udivdi3`/`__umoddi3` (Knuth D add-back, `INT64_MIN`, all sign combos), `__unpack_d`/`__pack_d` (61-bit overflow regression)/`__negdf2`/`dpsub`/`dpcmp`/`fpmul`, `__kernel_rem_pio2f`, `_i2b`, `001BE2B0` |
| `test_mpeg_ipu_mmi.py` | ALL 16 `_rix_000..111` & `_ri0_000..111` MMI half-pel motion compensation kernels (including all 6 previously unsampled ones) across rounding ties, `0xFF` saturation, split/single strips, and `qfsrv` byte shifts; `_copyAddRefImage`/`_copyRefImage`; `00104BD0` MV wraparound; MPEG/IPU SDK & `_sceMpegFlush`/`_sliceA0`/`_ipuVdec` regressions |
| `test_gs_dma_sdk.py` | `sceGsSetDefClear` (11-arg EABI stack slots), `sceGsSetHalfOffset`, `sceGsResetPath`, `sceGsSetDefDrawEnv`/`DrawEnv2`/`LoadImage`/`StoreImage` (`PSMCT32/24/16`, `PSMT8/4`), `sceGsSyncPath`, `QueuePeekReadDone` (car-select bisect), `sceSifRegisterRpc`/`RemoveRpc`/`RemoveRpcQueue`/`GetNextRequest` (empty/head/mid/tail/miss), `new_iob`, `sceCdPosToInt` BCD boundaries, `sceCdGetReadPos`, `sceSifWriteBackDCache` |
| `test_vu0_vector_matrix.py` | All 44 VU0/COP2 vector, matrix, quaternion, and geometry ASM functions: Euler<->matrix (`00121780`/`001218D0` incl. gimbal lock), 4-lane `w`-component sentinel checks (`001484C0..00148720`, `00148600`), unsampled `0014D800` & `00154D10`, `00154B90` NULL camera fallback, `00162450` (`vcallms 0x1a8`), `001630A0` XZ bounds, `001A9E70` basis matrix, EE chop-toward-zero & in-place aliasing |
| `test_engine_core_particles.py` | `00123190`, `00126A90` (gate/NULL/`w=1.0f`), `00127D30` tagged search, `00127E70`/`00127ED0` circular PRNG wraparound, **`00134300` `$v0` preservation ABI contract**, `0013E3C0` 64B quad copy, engine initializers, particle emitters & `00131150`/`00131E30`/`00134110` regressions |
| `test_car_physics_collision_stunts.py` | `0014F6E0` (VU0 projection `car+0x1A0 & 8`, dead-rebound `<1.5018656f` guard), `00143150` (`0.85*pi`/`0.95*pi` landing forgiveness + `$a0` cross-call contract), `001378D0` airborne/stunt physics, `00137780`/`00137600`/`00137490`/`00137460` trick & boost scoring, `001424C0` (`vcallms 0x160`), plus all 32 remaining car physics/collision naked ASM functions |
| `test_world_scene_camera_ai_powerups.py` | **`00156830` 128-bit `$a0` ABI** (verifying `hi64 != 0` with `lo64 == 0`), `0015FC10` max-float search, `00162670` multi-layer `outNormal == NULL` regression, `00177800`/`00179C70` AI fork `0xFFFE` & respawn counter regressions, `0017F790` dual-slot HUD regression, `001BDB80` projectile case 6/8, plus all 50 remaining world/camera/AI/powerup ASM functions |
| `test_frontend_renderer_hud.py` | `001C5BB0` 36-entry table, `001D0180` `& 0xFF` wrap, `001D5750` `0.002f + val2` EE chop, `001C1F40`/`001C0F60`/`001C1A20` split-strip SPR/DMA batcher regressions (`cnt=30/38/75/80`), `001BBD60` lens flare, `001BA0C0` FBMSK, `001AA990` beam, `001D5E30` `$v0`, plus all 43 remaining frontend/renderer/HUD ASM functions |
| `test_tiny_thunks_and_stubs.py` | ALL 52 EE syscall stubs (synthetic syscall number + `$a0-$a3` forwarding) and ALL 84 tiny (`<=4` insn) non-syscall naked thunks/wrappers |
| `test_deep_asm_handcrafted.py` | Hand-crafted `must_reach`-verified deep branch tests for 14 large low-coverage ASM functions (`00162670` 100%, `00135E90` 99.2%, `001463D0` 96.0%, `00182120` 96.0%, `0012D0C0` 95.7%, `001733A0` 93.2%, `001424C0` 88.9%, `00134C40` 88.2%, `001218D0` 81.7%, `001AA990` 78.2%, `00132970`/`00133980`, `00161DC0`/`0016C3A0`) |
| `test_deep_asm_handcrafted_2.py` | Second batch of hand-crafted deep branch tests targeting the largest remaining `<80%` ASM functions (`001A8BD0` 99.0%, `00161DC0` 98.7%, `0016C3A0` 98.4%, `001573D0` 95.2%, `00170A70` 94.7%, `001378D0` 92.5%, `00183C10` 89.4%, `00120E60` 82.9%, `00132970` 76.2%, `00133980` 85.9%, `00191A80` 44.7%, `0013F580` 33.5%) |
| `test_deep_branch_coverage.py` | Deterministic C++ `FastContext` replay of **1,650** curated coverage-maximizing branch vectors (`branch_vectors.json` for 77 ASM functions + `c_branch_vectors.json` for 386 pure-C functions, harvested offline by `tests/harvest_branch_vectors.py`, incl. 6 explicit pure-C bug regression vectors) |
| `test_all_sampled_c_functions.py` | Complete bit-exact sweep of ALL **1,499** sampled pure-C functions across 12 subsystem address bands (`4,468` recorded samples replayed via C++ `FastContext`) |
| `test_unsampled_asm_functions.py` | Synthetic branch tests for ALL **26** previously unsampled ASM functions (incl. `00100008` `entry` 100%, `00168090` main loop 100%, `kprintf`/`scePrintf`/`_printf_r`, `setjmp`/`longjmp`, `sceVif0Pk*`, `sceGs*`, `001C1FA0`, `0012F0B0`, `0015D850`) — **478/478 ASM functions covered** |
| `test_unsampled_c_libc_softfloat.py` | Synthetic edge-case tests for ALL **32** remaining unsampled libc/newlib/mprec/IEEE-754 softfloat pure-C functions (`_lshift`, `_sprintf_r`, `_pow5mult`, `_d2b`, `_s2b`, `_diff`, `_quorem`, `strtod`, `vsprintf`, `snprintf`, `dpadd`/`dpmul`/`dpdiv`, `fpadd`/`fpsub`/`fpdiv`, etc.) |
| `test_unsampled_c_sdk_core.py` | Synthetic tests for ALL **47** remaining unsampled GS/MPEG/RAW8/POSIX/Kernel/Thread/DECI2/TTY/itof/printfloat pure-C functions (incl. `InitThread`, `topThread`, `_getpic`, `sceGsExecStoreImage`, `sceMpeg*`, `sceTty*`) |
| `test_unsampled_c_sdk_io.py` | Synthetic tests for ALL **67** remaining unsampled SIF/FileIO/SifLoadFile/libpad/libcdvd/libmc pure-C functions (incl. `sceSifRpcLoop`, `fs_read_intr`, `_Cdvd_cbLoop`, `sceMc*`, `scePad*`, `sceCd*`, `sceOpen`/`Read`/`Write`/`Lseek`) |
| `test_unsampled_c_game.py` | Synthetic tests for ALL **49** remaining unsampled / bad-sample game pure-C functions (incl. `0017E330`, `0019A3A0`, `00153580`, `0015CA20`, `0017DF60..0017E200`, `001A5B00`, `001B6100`, `001B88E0`, `001BE750`) |

### 3. Integration Tests (`tests/integration/` — 3 Modules)
| Module | What It Proves |
| :--- | :--- |
| `test_call_trees.py` | Whole-C-build (`work/tree/img`) vs Original ELF across 36 major subsystem roots (physics, stunts, world, terrain, actors, AI, power-ups, particles, renderer, HUD, frontend screens, MPEG, core init) |
| `test_savestate_lockstep.py` | Multi-frame full-32MB-RAM lockstep (`work/_ss/c01_*`, 60–150 frames per scenario, 450 frames total) for ground driving, backflip launch + boost, diagonal 360° roll landing forgiveness, and failed roof landing + auto-flip recovery (0-byte RAM divergence) |
| `test_abi_and_invariants.py` | Codebase-wide static & ABI gates: `proto_lint` (<=42 baseline), `_selfloop_scan` (no hoisted `b .` loops), `_gp_ptr_audit` (0 pointer-as-array bugs), and explicit `$v0` return contracts (`00158530`, `00158820`, `0015BEC0`, `001A5C30`, `00186AB0`, `00119CE8`) |

### 4. Live PCSX2 Sandbox A/B Tests (`tests/sandbox/`)
53 end-to-end live PCSX2 A/B scenarios across 6 categories (`physics`, `stunts`, `powerups`, `props`, `ai`, `tracks_ui`). See [tests/sandbox/README.md](sandbox/README.md).
