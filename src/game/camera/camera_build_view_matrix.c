/* @orig func_001542E0 0x001542E0 */
#include "ps2types.h"

extern void math_build_screen_mtx(f32 *dst, f32 f12, f32 f13, f32 f14, f32 f15, f32 f16, f32 f17, f32 f18, f32 f19, f32 f24); /* func_00121FA0 */

/* VU0 microprogram 0x318 (rigid inverse). Lanes moved with MOVE/MR32 are bit copies; lanes built with
 * ADD vf0 + x (out[1], out[2], out[6], out[8]) flush denormals and turn -0 into +0, unlike ps2_vinv_mat4x4. */
static inline void vinv_mat4x4_318(f32 *dst, const f32 *src) {
    /* writes dst directly (no 64-byte temporary): dst (cam+0x180) and src (cam+0x2c0) never overlap */
    const f32 z = 0.0f;
    f32 nx = z - src[12];
    f32 ny = z - src[13];
    f32 nz = z - src[14];
    f32 o0 = src[0], o1 = z + src[4], o2 = z + src[8];
    f32 o4 = src[1], o5 = src[5], o6 = z + src[9];
    f32 o8 = z + src[2], o9 = src[6], o10 = src[10];
    dst[0] = o0;  dst[1] = o1;  dst[2] = o2;   dst[3] = src[3];
    dst[4] = o4;  dst[5] = o5;  dst[6] = o6;   dst[7] = src[7];
    dst[8] = o8;  dst[9] = o9;  dst[10] = o10; dst[11] = src[11];
    dst[12] = o0 * nx + o4 * ny + o8 * nz;
    dst[13] = o1 * nx + o5 * ny + o9 * nz;
    dst[14] = o2 * nx + o6 * ny + o10 * nz;
    *(u32 *)&dst[15] = 0x3F800000;   /* 1.0f as bits: a float constant would be kept in $f20+ across the call */
}

/* Reserved: GCC never allocates or saves them, so they are saved by hand in the original's layout. */
register u64 r_s0 __asm__("$16");
register u64 r_s1 __asm__("$17");
register u64 r_s2 __asm__("$18");
register f32 rsv_f20 __asm__("$f20");
register f32 rsv_f21 __asm__("$f21");
register f32 rsv_f22 __asm__("$f22");
register f32 rsv_f23 __asm__("$f23");
register f32 rsv_f24 __asm__("$f24");
register f32 rsv_f25 __asm__("$f25");

/* Stack layout as the original (frame 0x50): the 10th float argument at sp+0, s0 at 0x10, s1 at 0x20, s2 at 0x30,
 * ra at 0x40. A bigger GCC frame ran 00121FA0 0x10 deeper and its remains reached the DMA buffer (tree 001C6A90). */
#define s0 ((u8 *)(u32)r_s0)
void camera_build_view_matrix(void *cam_arg) {
    volatile u64 save[7];   /* sp+8 (after the outgoing-argument slot): save[1..] = sp+0x10.. */
    f32 f0, f1, f2;
    u32 v0;

    save[1] = r_s0;
    save[2] = 0;
    save[3] = r_s1;
    save[4] = 0;
    save[5] = r_s2;
    save[6] = 0;
    r_s0 = (u64)(s64)(s32)cam_arg;

    f0 = (0.5f * *(f32 *)(s0 + 0x428)) * *(f32 *)(s0 + 0x474);
    *(f32 *)(s0 + 0x468) = f0;

    v0 = GP32(0x342c);
    f2 = GPF32(-0x0e24);
    if (v0 >= 81u) {
        u32 d = v0 - 80u;
        f32 df = (f32)d;
        f32 scaled = 0.05f * df;
        if (scaled > f2) {
            f2 = scaled;
        }
    }

    if (f2 > 0.0f) {
        *(f32 *)(s0 + 0x4b4) = (4.0f * f2) / *(f32 *)(s0 + 0x468);
    } else {
        *(u32 *)(s0 + 0x4b4) = 0;
    }

    *(u32 *)(s0 + 0x5b4) = 0;

    {
        union { u32 u; f32 f; } cvt;
        const f32 *log_tbl = (const f32 *)GP32(0x0940);
        s32 exp_unbiased;
        u32 mant_idx;
        cvt.f = 0.0016181230312213302f * *(f32 *)(s0 + 0x468); /* 0x3ad41733 */
        exp_unbiased = (s32)((cvt.u >> 23) & 0xffu) - 127;
        mant_idx = (cvt.u >> 13) & 0x3ffu;
        f1 = (f32)exp_unbiased + log_tbl[mant_idx];
        *(f32 *)(s0 + 0x5b8) = -4.0f - f1;
    }

    {
        f32 prod = *(f32 *)(s0 + 0x458) * *(f32 *)(s0 + 0x47c);
        *(f32 *)(s0 + 0x460) = prod;
        *(f32 *)(s0 + 0x464) = 1.0f / prod;
    }

    *(f32 *)(s0 + 0x4b8) = *(f32 *)(s0 + 0x470) * *(f32 *)(s0 + 0x480);
    *(f32 *)(s0 + 0x4bc) = *(f32 *)(s0 + 0x470) * *(f32 *)(s0 + 0x464);

    {
        union { u32 u; f32 f; } c1, c2;
        c1.u = 0x3787bcedu;
        c2.u = 0x4b7ff05fu;
        *(f32 *)(s0 + 0x4ac) = c1.f * *(f32 *)(s0 + 0x468);
        *(f32 *)(s0 + 0x4b0) = 2048.0f;

        math_build_screen_mtx(
            (f32 *)(s0 + 0x280),
            *(f32 *)(s0 + 0x468),
            -(*(f32 *)(s0 + 0x478)),
            (-(*(f32 *)(s0 + 0x47c))) * *(f32 *)(s0 + 0x49c),
            *(f32 *)(s0 + 0x420),
            *(f32 *)(s0 + 0x424),
            1.0f,
            c2.f,
            *(f32 *)(s0 + 0x4ac),
            2048.0f
        );
    }

    vinv_mat4x4_318((f32 *)(s0 + 0x180), (const f32 *)(s0 + 0x2c0));
    /* vcallms 0x0 (ps2_vmul_mat4x4 without its 64-byte temporary: the three matrices do not overlap) */
    for (s32 c = 0; c < 4; c++) {
        ps2_vmul_mat4x4_v4((f32 *)(s0 + 0x140) + c * 4, (const f32 *)(s0 + 0x280), (const f32 *)(s0 + 0x180) + c * 4);
    }
    r_s0 = save[1];
}
