# Naked ASM -> Pure C Migration Tracker (`SLUS_201.74`)

Inventory and migration progress of all **407** functions that started as `__attribute__((naked))` in `work/*/candidate.c`.

## Summary

| Category | Description | Initial | Migrated to Pure C | Remaining Naked | Notes |
| :--- | :--- | :---: | :---: | :---: | :--- |
| **N3** | Tiny Scalar & FPU (2-10 insns) | 59 | **59** | **0** | Complete |
| **N2** | Tail-Jump Thunks (2-6 insns) | 33 | **33** | **0** | Complete |
| **N4** | Small Scalar & FPU (12-39 insns) | 28 | **28** | **0** | Complete |
| **N6** | Pure VU0 Vector/Matrix (6-111 insns) | 9 | **9** | **0** | Complete |
| **N5** | Medium/Large Scalar & FPU (43-410 insns) | 8 | **8** | **0** | Complete |
| **N7** | MMI / 128-bit (`lq`/`sq`/`p*`) | 100 | **100** | **0** | Complete |
| **N8** | Combined VU0 + MMI (17-3,394 insns) | 92 | **92** | **0** | Complete |
| **N1** | COP0 / `sync` / `di`/`ei` / `cache` | 25 | **25** | **0** | Complete |
| **N0** | EE Kernel `syscall` Stubs | 53 | **53** | **0** | Complete |
| **TOTAL** | | **407** | **407** | **0** | **Pure C total: 2,172 / 2,172 (100.0%)** |

## Remaining naked functions outside N0 — reasons

| Function | Insns | Reason |
| :--- | ---: | :--- |
| — | | none: every function is C |

## Inline asm that remains inside C functions

No function is naked. What stays inline asm is single instructions C cannot express:

| Instructions | Why |
| :--- | :--- |
| `syscall` | EE kernel calls: the 52 N0 stubs (`li $v1,N` + `syscall`, arguments taken from $a0..$t3 as they are on entry) and `_start`'s SetupThread / SetupHeap. GCC 15.2 has no syscall builtin (`__builtin_mips_syscall` is unknown: implicit-declaration warning) |
| `di` / `ei` / `sync` / `sync.p` (some as `.word`) | COP0 interrupt masking and pipeline barriers in the kernel / SIF / DMA helpers. For -march=r5900 GCC emits no instruction at all for `__sync_synchronize()`, `__atomic_thread_fence(__ATOMIC_SEQ_CST)`, `__atomic_signal_fence` or a seq-cst `__atomic_load_n` (probed at -O1/-O2/-Os), and has no `ei`/`di` builtin |
| `mfc0` (TagLo in the D-cache helpers, Count, Status) | the `cache` ops themselves are C now: `__builtin_mips_cache(op, addr)` in 00109BB8, 00109CF0 and 0010BCB0 (replay/vary/tree/unit MATCH). COP0 register reads have no builtin (`__builtin_mips_mfc0` in 00108AA0 / 00121230 / 001A7770 is a macro in `ps2types.h` that wraps inline asm); the only MIPS system builtin it has is `__builtin_mips_cache` |
| VU0 register interface (12 statements) | all VU0 *computation* is C now, including every microprogram:<br>  - macro ops (add/sub/mul/scale, multiply-accumulate, cross product, min/max clamp, projection, reject, ring point, matrix x vector, `sqc2 $vf0`) in 0013A6D0, 0013F580, 0014E240, 00158E00, 0015ADB0, 001718F0, 00132970, 00145050, 00163400;<br>  - the `vrsqrt` normalisers (0013A6D0, 00158E00, 0014E240, 0015ADB0, 001718F0, 00163400) with `vu_rsqrt`, a C VRSQRT that matches the emulator's VU model (chopped sqrt, then chopped divide, each corrected from the round-to-nearest FPU result with an exact 24x24-bit integer test; a Python port of the algorithm had 0 mismatches on 200,000 random inputs);<br>  - microprograms disassembled from the game's microcode (scratchpad `vudis.py`) and translated lane by lane: 0x0 (4x4 product: 00132970, 001718F0), 0x100 (transpose x vector: 0013A6D0), and the whole 00163400 collision kernel (0x848 corners + AABB, 0xAD0 axes, 0x3B8 10-axis separating test that branches on the MAC sign flag, 0xA00 contact rows).<br>What stays asm is only the hand-over of values that live in VU registers *between* functions, which C cannot read or write:<br>  - inputs: `sqc2 $vf20..$vf27` in 0014E240 (the box corners its callers leave there), `sqc2 $vf24..$vf27` in 001B4EA0 / 001CE6E0, `qmfc2 $vf14` (w lane) in 00162450, `qmfc2 $vf8` (w lane) in 0013A6D0 (microprogram 0x100's MULAw reads vf8.w in the same pair that rewrites it, so it uses the value left by earlier code);<br>  - outputs: `lqc2 $vf20..$vf27`, `lqc2 $vf8` and two `lqc2 $vf14` in 00163400 (001573D0 reaches 00162450's vf14.w read right after it), `lqc2 $vf8` in 001718F0 / 00132970, and `qmtc2 $vf8` in 0013A6D0 (the vf8 that microprogram 0x100 leaves for the next call).<br>The difftest oracle (`difftest.py`, `tests/oracle.py`) supplies those registers from the samples' VU state; a memory hand-over needs an oracle change and has not been properly tried. KNOWN GAP: about 28 other originals also leave vf8 / vf14 / vf20..27 (mostly `vcallms 0x0` users converted in earlier sessions) and their C does not, so the stale lanes above can differ live (1.0 in all 8 samples; sandbox passes) |
| `pcpyud` / `pcpyld` / `sq` | 128-bit register halves (00156830 takes its argument in the full 128-bit $a0; 00191A80 clears argument upper halves the original's `paddub` moves zero; `_start` BSS clear). GCC's 128-bit vector types are lowered to 64-bit pairs on this target: a `u128` store becomes two `sd` (not `sq`), and a `u128` register variable in `$4` reads its upper element from `$5` (probed) |
| `move $gp` / `move $sp` (`_start`) | the entry point establishes $gp and the main thread stack before any C can run |

### Former inline asm that is C now

| Instructions | C form |
| :--- | :--- |
| FPU `mula`/`madd`/`adda`/`msub`/`suba` chains | plain C in the original operation order (EE `madd.s` = chop(acc + chop(a*b)), the same as `mul.s` + `add.s`); `fpu_dot4` (0015ADB0) first failed vary only because of a wrong association |
| `sqrt.s` | `__builtin_sqrtf` |
| `multu` + `mfhi`/`mflo` (0011D738) | four 16x16->32 partial products (a plain `(u64)a*b` becomes a `__muldi3` call at -O1) |
| `move %0,$sp` / `addiu %0,$sp,N` (32 functions, 47 statements) | `__builtin_stack_address()` followed by an empty `asm volatile("" : "+r"(p))` barrier (no instruction): GCC emits the `move` itself, and the opaque pointer means no `N($sp)` offset is visible to the frame_parity pass (`ps2tr/gcc_stack.py`), which shifts every visible offset at or above GCC's own frame size as if it were an incoming argument. For `addiu` a second barrier after `+ N` keeps GCC from holding base and sum in two registers (0012F6D0, 0017F0E0, 001C6A90: the extra callee-saved save landed on the in-place struct). The empty barrier is still an asm statement |
| `vcallms` / VU0 macro code | see the VU0 row above |

Register bindings (`register T x __asm__("$n")` plus an empty `__asm__ volatile("" ...)`) are not instructions: they pin values to the original's registers (callee-saved mirroring, hidden register contracts).

## Techniques used for the migrations (see also the session notes in `work/_session_20261128/`)

- **frame_parity**: C `$sp` equals the original's, so stale-stack buffers are used in place (`__builtin_stack_address()` made opaque with an empty asm barrier, then the offset in C; a visible `N($sp)` above GCC's own frame would be rewritten by the parity pass).
- **Callee-saved mirroring**: reserve every s-reg/FPR the original never uses at file scope and pin the ones it does use to the original's values with local register variables kept live by an empty `asm` before *and after* every call (callees spill them into stack later read uninitialised).
- **Sibling calls**: originals that reach their callee with `j` get `#pragma GCC optimize ("optimize-sibling-calls")` so the callee runs at the original stack depth.
- **Varargs**: EE varargs wrappers take the variadic registers as fixed `u64` parameters and spill them with `sd` into the original 8-byte slots.
- **Hidden register contracts**: when an original caller still runs as MIPS it may read a caller-saved register the original callee never writes (0013A6D0 re-reads $v0 after 0013A090; 0015ADB0 reads $a2 after 00157080; 00137780 keeps using $a0 after 00137460; 00163CB0 returns count - incoming $a2 when nothing is closer). The C keeps those registers intact. `work/_session_20261128/regleak_scan.py` finds them statically; `ddmin_metric.py` finds live-metric culprits.
- **128-bit register upper halves**: the original compiler moves values with `paddub` (full 128 bits) while GCC's `move`/`li` keep the destination's upper 64 bits; when a callee keeps an argument in an s-reg that its callees spill with `sq`, the upper half becomes stale stack read back later (00191A80 -> 001C6A90: `pcpyld $4,$0,$4`.. before the call).

## N3 — Tiny Scalar & FPU (2-10 insns) (59/59 Migrated)

**Migrated to Pure C:** `001001D0`, `001075A8`, `001077D0`, `001077E0`, `00107D28`, `00107EE0`, `00109810`, `00109AB0`, `0010B9B0`, `00117AB8`, `00118810`, `00122740`, `001264A0`, `00126680`, `001272C0`, `001272D0`, `00127B00`, `0012B370`, `0012B380`, `0012B390`, `0012B800`, `0012B870`, `0012B880`, `0012B8E0`, `0012B8F0`, `0012B900`, `0012B970`, `0012C1A0`, `0012C1F0`, `0012D540`, `0012DF10`, `001300D0`, `00134A40`, `00154A20`, `0015DB80`, `00160170`, `00163CA0`, `00164360`, `0016BCC0`, `0016FC70`, `0016FD30`, `00170370`, `00170580`, `0017B4E0`, `0017BA70`, `0017EBB0`, `00182FE0`, `001A2110`, `001C4C90`, `001CA060`, `001D0180`, `001D01A0`, `001D4430`, `001D4590`, `001D5750`, `001D5770`, `001D5A40`, `001D61A0`, `001D6760`

## N2 — Tail-Jump Thunks (2-6 insns) (33/33 Migrated)

**Migrated to Pure C:** `00118A50`, `00121720`, `001234B0`, `00126690`, `00127540`, `00128020`, `0012ABF0`, `001361E0`, `00154A10`, `0015A5E0`, `0016B070`, `0016FD20`, `00173D20`, `0017F0D0`, `0019BA80`, `001A78C0`, `001A9E60`, `001AB430`, `001ABFA0`, `001AC700`, `001B62A0`, `001B7BF0`, `001B7C00`, `001B9AD0`, `001BE430`, `001C2A50`, `001C2F60`, `001CDD10`, `001D28A0`, `001D6790`, `001D7650`, `001D7790`, `001D7BB0`

## N4 — Small Scalar & FPU (12-39 insns) (28/28 Migrated)

**Migrated to Pure C:** `00101900`, `00104BD0`, `001081C8`, `0010A708`, `0010ACE0`, `0010B568`, `0010B5A0`, `0010BB10`, `0010BB50`, `0010FCF0`, `001104C0`, `00112238`, `001158C0`, `00115C10`, `0011A3C0`, `0011A888`, `0011EA40`, `0011ED78`, `0011F308`, `0011F548`, `00127E70`, `00127ED0`, `0012FB80`, `0012FBF0`, `00130030`, `00134300`, `001CAB30`, `001D66F0`

## N6 — Pure VU0 Vector/Matrix (6-111 insns) (9/9 Migrated)

**Migrated to Pure C:** `00141370`, `001484C0`, `00148510`, `00148570`, `00148700`, `00148720`, `00154120`, `00155B10`, `001CDD20`

## N5 — Medium/Large Scalar & FPU (43-410 insns) (8/8 Migrated)

**Migrated to Pure C:** `0010AFA0`, `001104F0`, `00110FA0`, `001112D0`, `00111900`, `0011A758`, `0011D738`, `0013A090`

## N7 — MMI / 128-bit (`lq`/`sq`/`p*`) (100/100 Migrated)

**Migrated to Pure C:** `00102ED8`, `00102F50`, `00102FE8`, `001030A0`, `00103170`, `00103220`, `001032D8`, `001033D0`, `001034D0`, `00103578`, `00103628`, `00103710`, `001037F8`, `001038D8`, `001039A8`, `00103AD0`, `00103BE8`, `00103C48`, `0010FE20`, `0011946C`, `0011954C`, `001195E0`, `0011ACD4`, `0011AE00`, `0011B058`, `0011B190`, `0011DDA0`, `00122750`, `00123190`, `00126A90`, `00127D30`, `0012B830`, `0012B890`, `0012B8B0`, `0012C210`, `0012C460`, `0012F6D0`, `00135980`, `00136080`, `0013E3C0`, `00144920`, `00144B30`, `001460E0`, `0014DBD0`, `001532A0`, `00156140`, `00156190`, `00156830`, `00156F50`, `0015C400`, `0015C9A0`, `0015CCB0`, `0015D510`, `0015E970`, `0015EA90`, `0015FC10`, `00160840`, `001630A0`, `00166480`, `00168090`, `001697C0`, `0016B080`, `0016BD60`, `0016E1B0`, `0017A680`, `0017BA80`, `0017D8C0`, `0017F0E0`, `00181A50`, `00182120`, `00183C10`, `00184A60`, `00189530`, `00191A80`, `0019BA90`, `0019FA20`, `001A0F20`, `001A7C10`, `001AA610`, `001AC7D0`, `001AD9C0`, `001ADE10`, `001AEE10`, `001B0990`, `001B4640`, `001B9B30`, `001C2C70`, `001C4BF0`, `001C5BB0`, `001CC950`, `001CF040`, `001D01E0`, `001D0240`, `001D2600`, `001D2810`, `001D3C40`, `001D3D10`, `001D4BA0`, `001D6070`, `001D7630`

## N8 — Combined VU0 + MMI (17-3,394 insns) (92/92 Migrated)

**Migrated to Pure C:** `00121780`, `00121FA0`, `0012D2A0`, `00130F30`, `00132970`, `00133980`, `00133DA0`, `00135E90`, `001361F0`, `001392D0`, `00139910`, `00139A40`, `0013A6D0`, `0013DD00`, `0013E7A0`, `0013EDE0`, `0013F580`, `00143150`, `00145050`, `001461D0`, `00146F50`, `00147150`, `00147610`, `00148600`, `001489D0`, `00148D80`, `00149050`, `001493E0`, `001498E0`, `00149C60`, `0014A630`, `0014AFE0`, `0014B4F0`, `0014C870`, `0014CC40`, `0014D0A0`, `0014D6E0`, `0014D800`, `0014D860`, `0014DEB0`, `0014E240`, `0014F3A0`, `0014F6E0`, `0014FEA0`, `00150820`, `001513C0`, `00151E90`, `00152780`, `00153360`, `001534A0`, `001542E0`, `00154540`, `001545F0`, `00154690`, `00154B90`, `00154E30`, `001550B0`, `00155170`, `00155220`, `001553E0`, `00155B60`, `00157080`, `00158E00`, `0015A310`, `0015ADB0`, `0015B9F0`, `0015BC70`, `00160640`, `00160860`, `00160E40`, `001623A0`, `00162450`, `00163400`, `00163CB0`, `00168580`, `0016A910`, `0016B4C0`, `0016DAE0`, `001705A0`, `00170A70`, `001718F0`, `00179E50`, `0017ED20`, `00180240`, `00181B90`, `001A86E0`, `001A8BD0`, `001C2A60`, `001C51F0`, `001C6A90`, `001CAD20`, `001D4AF0`

## N1 — COP0 / `sync` / `di`/`ei` / `cache` (25/25 Migrated)

**Migrated to Pure C:** `001001E0`, `00100828`, `00107168`, `00108920`, `00108CD8`, `00109BB8`, `00109C60`, `00109CF0`, `00109E28`, `00109E90`, `00109EF8`, `00109F60`, `00109FC8`, `0010A038`, `0010B678`, `0010BCB0`, `0010C880`, `0010C910`, `0010C990`, `0010CA18`, `0010CC88`, `00163DD0`, `00165260`, `001A7970`, `001BE2A0`

## N0 — EE Kernel `syscall` Stubs (53/53 Migrated)

**Migrated to Pure C:** `00100008`, `00108FA0`, `00108FC0`, `001090A0`, `001090B0`, `001090D0`, `001090E0`, `001090F0`, `00109100`, `00109110`, `00109120`, `00109130`, `00109140`, `00109150`, `00109160`, `00109170`, `00109180`, `00109190`, `001091A0`, `001091C0`, `001091E0`, `00109230`, `00109250`, `00109290`, `001092A0`, `001092C0`, `001092D0`, `001092E0`, `00109310`, `00109320`, `00109380`, `001093A0`, `001093B0`, `001093C0`, `001093D0`, `001093E0`, `001093F0`, `00109620`, `00109650`, `00109670`, `001096C0`, `001096E0`, `00109710`, `00109730`, `00109740`, `00109750`, `00109760`, `00109770`, `00109780`, `00109790`, `001097A0`, `001097B0`, `001097D0`
