# Inline ASM -> Pure C Migration Tracker (`SLUS_201.74`)

Inventory and migration status of all **71** non-naked functions in `work/*/candidate.c` that originally contained inline assembly (`__asm__`, `asm volatile`, `asm(...)`, or register-pinned `__asm__("$reg")`).

**Goal**: Migrate every function that can be expressed in standard/portable pure C while preserving **100% bit-exact Original-ELF-vs-C equivalence** across all unit tests, branch vectors, whole-C call trees, and 450-frame savestate lockstep tests.

## Summary

| Category | Description | Initial Count | Migrated to Pure C | Partially Stripped | Remaining Inline ASM |
| :--- | :--- | :---: | :---: | :---: | :---: |
| **A1** | Compiler barriers, unused `frame_pad` asm, symbol alias | 7 | **7** | 0 | **0** |
| **A2** | Scalar math (`sqrt.s`, `multu`, `mula.s`/`madd.s`) | 10 | **10** | 0 | **0** |
| **A3** | VU0 / COP2 vector & matrix math (incl. `vrsqrt`, `vcallms 0x000`/`0x160`) | 21 | **21** | 0 | **0** |
| **B** | Special caller-register ABI quirks (`$f22`, `$f1-$f4`, `$vf24-$vf27` stale lanes) | 4 | 0 | **2** (`001B4EA0`, `001CE6E0`) | **4** |
| **C1** | EE hardware `sync` memory barriers | 6 | 0 | 0 | **6** |
| **C2** | EE interrupt control (`di`/`ei`/`sync.p`/`mfc0 $12`) | 15 | 0 | 0 | **15** |
| **C3** | COP0 cycle counter (`mfc0 $9`) | 5 | 0 | **1** (`001BE2B0` `multu` -> C) | **5** |
| **C4** | Inline `syscall` (`-0x2f` `iGetThreadId`) | 2 | 0 | 0 | **2** |
| **C5** | VU0 control register read (`cfc2 $vi29` VPU-STAT) | 1 | 0 | 0 | **1** |
| **TOTAL** | | **71** | **38** | **3** | **33** |

> **Key Technical Breakthrough (`ps2_rsqrtf_rz` in `include/ps2types.h`)**:
> R5900 COP1 `add.s`/`sub.s`/`mul.s` use round-toward-zero (RZ), matching VU0, whereas COP1 `sqrt.s` and `div.s` use round-to-nearest (RN) while VU0 `vrsqrt` uses RZ. Adding a portable pure-C `ps2_rsqrtf_rz()` helper (exact 24x24->48-bit mantissa RZ correction, verified 0 mismatches across 100,020 floats) unlocked bit-exact pure-C migration for all VU0 normalize/cross-normalize functions (`001378D0`, `00150EB0`, `001573D0`, `00162670`, `0017B500`, `001A9E70`, `001C25B0`, `001CA070`).

---

## Category A1 — Compiler Barriers / Frame Padding / Symbol Alias (7 / 7 Migrated)

| Addr | Insns | Cov | Former Inline ASM | Status | Migration Notes |
| :--- | :---: | :---: | :--- | :---: | :--- |
| `001463D0` | 323 | 96.0% | `__asm__ volatile("" : : "r"(frame_pad) : "memory")` | **Done (Pure C)** | Removed dummy pad (`frame_parity = true` handles frame size) |
| `0014FCF0` | 66 | 93.9% | `extern void eabi_func_0014F6E0(void) __asm__("func_0014F6E0")` | **Done (Pure C)** | Declared exact `func_0014F6E0` prototype with function-pointer cast |
| `0016C3A0` | 123 | 94.3% | `__asm__ volatile("" ::: "memory")` | **Done (Pure C)** | Removed redundant anti-sibcall barrier (`-fno-optimize-sibling-calls`) |
| `001A5E20` | 192 | 93.2% | `__asm__ volatile("" ::: "memory")` | **Done (Pure C)** | Removed redundant anti-sibcall barrier |
| `001A6120` | 226 | 87.2% | `__asm__ volatile("" ::: "memory")` | **Done (Pure C)** | Removed redundant anti-sibcall barrier |
| `001A6F90` | 175 | 85.1% | `__asm__ volatile("" :: "r"(frame_pad))` | **Done (Pure C)** | Removed dummy pad barrier |
| `001CAC40` | 55 | 94.5% | `__asm__("" : "=r"(ctx) : "0"(D_001ED950))` | **Done (Pure C)** | Replaced with direct `ctx = D_001ED950` |

## Category A2 — Scalar Math Helpers (10 / 10 Migrated)

| Addr | Insns | Cov | Former Inline ASM | Status | Migration Notes |
| :--- | :---: | :---: | :--- | :---: | :--- |
| `0011CDE0` | 443 | 73.8% | `multu` / `mflo` / `mfhi` | **Done (Pure C)** | `(u64)a * (u64)b` (R5900 GCC emits native `multu`) |
| `0011DE00` | 372 | 78.2% | `multu` / `mflo` / `mfhi` | **Done (Pure C)** | `(u64)a * (u64)b` |
| `0011E3D0` | 336 | 80.7% | `multu` / `mflo` / `mfhi` | **Done (Pure C)** | `(u64)a * (u64)b` |
| `0011FAA0` | 125 | 90.4% | `multu` / `mflo` / `mfhi` | **Done (Pure C)** | `(u64)a * (u64)b` |
| `00130C30` | 189 | 94.2% | `sqrt.s` | **Done (Pure C)** | `sqrtf(randFrac)` |
| `00136F30` | 306 | 93.5% | `mula.s` + `madd.s` | **Done (Pure C)** | `a + ((rpm * t) + (b * rpm))` (bit-exact EE RZ rounding) |
| `00148760` | 155 | 87.1% | `sqrt.s` (`$f0` pinned) | **Done (Pure C)** | `sqrtf(x)` |
| `00157BB0` | 136 | 39.0% | `sqrt.s` | **Done (Pure C)** | `sqrtf(distSq)` |
| `0015DF90` | 208 | 72.1% | `sqrt.s` (`$f0` pinned) | **Done (Pure C)** | `sqrtf(x)` |
| `001760B0` | 1058 | 69.4% | `.word 0x46010084` (`sqrt.s $f2, $f1`) | **Done (Pure C)** | `sqrtf(x)` |

## Category A3 — VU0 / COP2 Vector & Matrix Math (21 / 21 Migrated)

| Addr | Insns | Cov | Former Inline ASM | Status | Migration Notes |
| :--- | :---: | :---: | :--- | :---: | :--- |
| `0012D050` | 27 | 100.0% | `lqc2`/`vmul`/`vmadd`/`sqc2` (mat4*vec4) | **Done (Pure C)** | `ps2_vmul_mat4x4_v4` |
| `00131A50` | 81 | 100.0% | VU0 `vaddax`/`vmaddx`/`vmax`/`vmini` | **Done (Pure C)** | 4-lane pure C float step + min/max |
| `00131E30` | 717 | 78.5% | `sqrt.s` + VU0 bounce/madd4/madd3 | **Done (Pure C)** | Pure C `vu0_bounce` + `sqrtf` + madd helpers |
| `00134C40` | 719 | 88.2% | 5 VU0 vec/mat helpers | **Done (Pure C)** | Pure C vec scale/add/madd + `ps2_vmul_mat4x4_v4` |
| `001378D0` | 1661 | 94.2% | 13 VU0/MMI/`sqrt.s` helpers | **Done (Pure C)** | Pure C vector/cross/rot3x3 + `ps2_rsqrtf_rz` |
| `001424C0` | 803 | 88.9% | `vcallms 0x160` + `vsub`/`vadd`/`vmulx` | **Done (Pure C)** | Pure C 3x3 transpose mul + 4-lane vec ops |
| `0014BD20` | 205 | 86.3% | VU0 `vaddax`/`vmaddx` | **Done (Pure C)** | 4-lane pure C madd |
| `00150EB0` | 324 | 99.1% | `abs.s` + VU0 `vrsqrt` normalize | **Done (Pure C)** | `fabsf` + `ps2_rsqrtf_rz` |
| `00154D10` | 70 | 67.1% | VU0 mat4*vec4 | **Done (Pure C)** | `ps2_vmul_mat4x4_v4` |
| `001573D0` | 459 | 95.4% | 5 VU0 vec/norm helpers | **Done (Pure C)** | Pure C vec ops + `ps2_rsqrtf_rz` |
| `00161DC0` | 308 | 99.0% | VU0 mat4*vec4 | **Done (Pure C)** | `ps2_vmul_mat4x4_v4` |
| `00162670` | 274 | 100.0% | VU0 `vrsqrt` normal normalize | **Done (Pure C)** | Pure C 3D normalize using `ps2_rsqrtf_rz` |
| `001733A0` | 487 | 93.2% | VU0 mat4*vec4 | **Done (Pure C)** | `ps2_vmul_mat4x4_v4` |
| `0017B500` | 313 | 93.3% | `lui`/`mtc1` + VU0 sub-norm/cross-norm | **Done (Pure C)** | Pure C union float const + `ps2_rsqrtf_rz` |
| `001A9E70` | 83 | 94.0% | VU0 sub/norm/cross/scale | **Done (Pure C)** | Pure C basis builder + `ps2_rsqrtf_rz` |
| `001AA990` | 546 | 78.2% | `vcallms 0x000` (mat4*mat4) + mat4*vec4 | **Done (Pure C)** | Pure C `B*A` mat4*mat4 + `ps2_vmul_mat4x4_v4` |
| `001B6C70` | 613 | 62.3% | VU0 mat4*vec3 (`vmaddw $vf0w`) | **Done (Pure C)** | Pure C affine 4x4 * vec3 |
| `001C1F40` | 387 | 57.6% | VU0 midpoint (`p0 + (p1 - p0) * 0.5f`) | **Done (Pure C)** | Pure C 4-lane midpoint |
| `001C25B0` | 294 | 97.6% | VU0 `vsub` + `vrsqrt` normalize | **Done (Pure C)** | Pure C sub + `ps2_rsqrtf_rz` |
| `001CA070` | 621 | 95.2% | VU0 `vsub.xyz` + `vrsqrt` normalize | **Done (Pure C)** | Pure C 3D sub + `ps2_rsqrtf_rz` |
| `001D4690` | 244 | 95.9% | VU0 `mfc1` + lerp4 | **Done (Pure C)** | Pure C 4-lane lerp |

## Category B — ABI-Bound Incoming Register Quirks (4 Remaining)

| Addr | Insns | Cov | Remaining Inline ASM | Status | Why Inline ASM Remains |
| :--- | :---: | :---: | :--- | :---: | :--- |
| `001218D0` | 376 | 81.7% | `mov.s %0, $f22` (1 insn) | ABI-bound | Reads incoming uninitialized `$f22` on gimbal branch |
| `0012D0C0` | 117 | 95.7% | `mov.s` `$f1..$f4` (4 insns) | ABI-bound | Reads caller-leftover `$f1..$f4` when `axisIndex > 2` |
| `001B4EA0` | 274 | 96.7% | `sqc2 $vf24..$vf27` (4 insns; was 18 asm sites!) | **95% Pure C** | All `vsub`/`vmaddy`/`vclipw`/`vmini`/`vmax`/`sqrtf` moved to pure C; 4 `sqc2`s preserve incoming stale `.y`/`.w` lanes written to RAM |
| `001CE6E0` | 263 | 97.0% | `sqc2 $vf24..$vf27` (4 insns; was 13 asm sites!) | **95% Pure C** | All `vsub`/`vmaddy`/`vclipw`/`vmini`/`vmax` moved to pure C; 4 `sqc2`s preserve incoming stale `.y`/`.w` lanes written to SPR |

## Category C — True PS2 EE Hardware Control Instructions (29 Remaining)

> Note: `mips64r5900el-ps2-elf-gcc` emits no instruction for `__sync_synchronize()` / `__atomic_thread_fence()`, so EE hardware `sync`, `di`/`ei`, `mfc0`, `syscall -0x2f`, and `cfc2 $vi29` genuinely require R5900 instructions (or platform HAL wrappers when porting off PS2).

### C1: EE Memory Barrier `sync` (6)
| Addr | Insns | Cov | Remaining Inline ASM | Notes |
| :--- | :---: | :---: | :--- | :--- |
| `00100640` | 121 | 86.0% | `sync` | `sceGsSetDefDrawEnv` DMA/GS fence |
| `00100DC8` | 121 | 92.6% | `sync` | `sceGsSetDefLoadImage` DMA/GS fence |
| `00100FB0` | 80 | 100.0% | `sync` | `sceGsSetDefStoreImage` DMA/GS fence |
| `00101988` | 120 | 85.8% | `sync` | `sceGsSetDefDrawEnv2` DMA/GS fence |
| `00101F40` | 205 | 85.4% | `sync` | MPEG DMA kick fence |
| `00106DA8` | 46 | 100.0% | `sync` + `ei` | MPEG/IPU DMA fence + interrupt enable |

### C2: EE Interrupt Control `di` / `ei` / `sync.p` / `mfc0 $12` (15)
| Addr | Insns | Cov | Remaining Inline ASM | Notes |
| :--- | :---: | :---: | :--- | :--- |
| `00103CD0` | 127 | 29.9% | `di`/`sync.p`/`mfc0 $12`/`ei` | MPEG/IPU critical section |
| `00107E10` | 52 | 100.0% | `di`/`sync.p`/`mfc0 $12`/`ei` | DMAC reset critical section |
| `00108AA0` | 116 | 100.0% | `di`/`sync.p`/`ei` | IPU FIFO critical section |
| `001099F8` | 43 | 69.8% | `di`/`sync.p`/`mfc0 $12`/`ei` | `sbrk` critical section |
| `00109D98` | 29 | 65.5% | `di`/`sync.p`/`mfc0 $12`/`ei` | Thread queue critical section |
| `0010A8E0` | 84 | 97.6% | `di`/`sync.p`/`mfc0 $12`/`ei` | Kernel queue critical section |
| `0010BB90` | 72 | 100.0% | `sync.l`/`ei` | SIF DMA handler |
| `0010BD60` | 111 | 21.6% | `di`/`sync.p`/`mfc0 $12`/`ei` | SIF init critical section |
| `0010BF48` | 41 | 85.4% | `di`/`sync.p`/`mfc0 $12`/`ei` | SIF packet alloc critical section |
| `0010C7F0` | 36 | 100.0% | `di`/`sync.p`/`mfc0 $12`/`ei` | SIF RPC critical section |
| `0010CA68` | 119 | 89.9% | `di`/`sync.p`/`mfc0 $12`/`ei` | SIF RPC bind critical section |
| `00120E60` | 216 | 82.9% | `di`/`sync.p`/`mfc0 $12`/`ei` | Heap alloc critical section |
| `00121230` | 149 | 65.8% | `di`/`sync.p`/`ei` | Heap free critical section |
| `001A7770` | 82 | 100.0% | `di`/`sync.p`/`ei` | Audio/SIF critical section |
| `001A7930` | 16 | 100.0% | `di`/`sync.p`/`mfc0 $12`/`ei` | Audio lock/unlock |

### C3: COP0 Cycle Counter `mfc0 $9` (5)
| Addr | Insns | Cov | Remaining Inline ASM | Notes |
| :--- | :---: | :---: | :--- | :--- |
| `0012C370` | 31 | 100.0% | `mfc0 %0, $9` | Frame start timestamp |
| `00163D40` | 29 | 100.0% | `mfc0 %0, $9` | Profiler/RNG timestamp |
| `00166D00` | 229 | 89.5% | `mfc0 %0, $9` (x2) | Frame timing delta |
| `00183B50` | 46 | 82.6% | `mfc0 %0, $9` | Frontend frame timing |
| `001BE2B0` | 37 | 91.9% | `mfc0 %0, $9` (`multu` migrated to pure C!) | Perf timer average |

### C4: Inline `syscall` (2)
| Addr | Insns | Cov | Remaining Inline ASM | Notes |
| :--- | :---: | :---: | :--- | :--- |
| `0010A310` | 37 | 100.0% | `syscall` (`-0x2f` `iGetThreadId`) | No separate `-0x2f` stub in binary (`00109290` is `+0x2f`) |
| `0010A428` | 38 | 100.0% | `syscall` (`-0x2f` `iGetThreadId`) | Same as above |

### C5: VU0 Control Register Read `cfc2` (1)
| Addr | Insns | Cov | Remaining Inline ASM | Notes |
| :--- | :---: | :---: | :--- | :--- |
| `00100AB0` | 197 | 34.5% | `.word 0x4842e800` (`cfc2 $2, $vi29`) | `sceGsSyncPath` VPU-STAT polling |
