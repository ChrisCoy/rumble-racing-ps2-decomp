/* @orig func_00121FA0 0x00121FA0 */
#include "ps2types.h"

/* Callee-saved registers the original spills: reserved, so GCC never uses them and they hold the caller's values. */
register f32 r_f20 __asm__("$f20");
register f32 r_f21 __asm__("$f21");
register f32 r_f22 __asm__("$f22");
register f32 r_f23 __asm__("$f23");
register f32 r_f24 __asm__("$f24");
register u64 r_s0 __asm__("$16");
register u64 r_s1 __asm__("$17");
register u64 r_ra __asm__("$31");   /* leaf function: GCC neither saves nor changes it */

/* The original's whole 0x90-byte frame. Its remains are read later: 00168580 copies a partly uninitialised stack matrix
 * to 001F0B00 / the DMA buffer (tree 001C6A90, 0019A3A0), so every slot must hold what the original leaves there. */
typedef struct {
    f32 f20, f21, f22, f23, f24;   /* 0x00 */
    u32 pad14[3];
    u64 s0, s0_hi;                 /* 0x20: sq */
    u64 s1, s1_hi;                 /* 0x30 */
    u64 ra, ra_hi;                 /* 0x40 */
    f32 m2[16];                    /* 0x50 */
} Frame_121FA0;

void math_build_screen_mtx(f32 *dst, f32 f12, f32 f13, f32 f14, f32 f15, f32 f16, f32 f17, f32 f18, f32 f19, f32 f24)
{
    Frame_121FA0 fr;
    f32 denom = (-f19) + f24;
    f32 f23 = ((-f18) * f19 + f17 * f24) / denom;
    f32 f20 = ((f24 * f19) * ((-f17) + f18)) / denom;
    s32 i;

    fr.s0 = r_s0;
    fr.s0_hi = 0;
    fr.s1 = r_s1;
    fr.s1_hi = 0;
    fr.ra = r_ra;
    fr.ra_hi = 0;

    for (i = 0; i < 16; i++) {
        dst[i] = 0.0f;
        fr.m2[i] = 0.0f;
    }
    dst[0] = f12;
    dst[5] = f12;
    dst[11] = 1.0f;
    dst[14] = 1.0f;

    fr.m2[0] = f13;
    fr.m2[5] = f14;
    fr.m2[10] = f20;
    fr.m2[12] = f15;
    fr.m2[13] = f16;
    fr.m2[14] = f23;
    fr.m2[15] = 1.0f;

    /* vcallms 0x0: dst = m2 * dst. A column only needs its own input column (loaded first), so no 64-byte temporary. */
    for (i = 0; i < 16; i += 4) {
        ps2_vmul_mat4x4_v4(dst + i, fr.m2, dst + i);
    }
    /* Float spills last: in the prologue gcc_stack.spill_parity would zero their 16-byte chunks, whose upper bytes the
     * original leaves untouched. */
    __asm__ volatile("" : : : "memory");
    fr.f20 = r_f20;
    fr.f21 = r_f21;
    fr.f22 = r_f22;
    fr.f23 = r_f23;
    fr.f24 = r_f24;
    __asm__ volatile("" : : "m"(fr));   /* the frame's contents outlive the call */
}
