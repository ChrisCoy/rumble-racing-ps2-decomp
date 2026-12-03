/* @orig func_00139A40 0x00139A40 */
#include "ps2types.h"

extern f32 track_query_ground(u16 **pLastPoly, f32 *pos, f32 *outNormal); /* func_00162670 */

void car_sample_wheel_ground(u8 *a0) {
    u8 *s5 = a0;
    u8 *s3 = s5 + 0x1A0;
    u8 *sub10 = *(u8 **)(s5 + 0x10);
    void (*fn4)(void *, void *) = *(void (**)(void *, void *))(sub10 + 4);
    f32 fwd[4];
    f32 pts[2][4] __attribute__((aligned(16)));
    s32 wheel_ok[4];
    s32 s1, s4 = 0, s0;

    if (fn4 != NULL) {
        fn4(sub10, *(u8 **)(s5 + 0x0C) + 0xD0);
    }

    {
        u8 *phys = *(u8 **)(s5 + 0x0C);
        fwd[0] = *(f32 *)(phys + 0xC0);
        fwd[1] = 0.0f;
        fwd[2] = *(f32 *)(phys + 0xC8);
        fwd[3] = 0.0f;
        if (__builtin_fabsf(fwd[0]) < 0.01f && __builtin_fabsf(fwd[2]) < 0.01f) {
            s1 = 1;
        } else {
            f32 lsq = fwd[0] * fwd[0] + fwd[1] * fwd[1] + fwd[2] * fwd[2] + fwd[3] * fwd[3];
            f32 inv = ps2_rsqrt_div_rz(1.0f, lsq);
            fwd[0] *= inv;
            fwd[1] *= inv;
            fwd[2] *= inv;
            fwd[3] *= inv;
            s1 = 2;
        }
    }

    for (s0 = 0; s0 < 4; s0++) {
        u8 *a1 = s3 + s0 * 4;
        const f32 *up = (const f32 *)(*(u8 **)(s5 + 0x0C) + 0xB0);
        const f32 *base220 = (const f32 *)(s3 + s0 * 0x10 + 0x220);
        f32 *a3 = (f32 *)(s3 + s0 * 0x40 + 0x410);
        const f32 *v580 = (const f32 *)(s5 + s0 * 0x40 + 0x580);
        f32 tmp80[4];
        f32 s_5d0 = -(*(f32 *)(a1 + 0x5D0));
        f32 s_10 = -(*(f32 *)(a1 + 0x10));
        f32 s_20 = *(f32 *)(a1 + 0x20);
        f32 f20 = 0.0f;
        f32 f4;
        s8 hit[2];
        s32 s2;

        tmp80[0] = up[0] * s_5d0;
        tmp80[1] = up[1] * s_5d0;
        tmp80[2] = up[2] * s_5d0;
        tmp80[3] = up[3] * s_5d0;

        a3[0] = base220[0] + tmp80[0];
        a3[1] = base220[1] + tmp80[1];
        a3[2] = base220[2] + tmp80[2];
        a3[3] = base220[3] + tmp80[3];

        tmp80[0] = v580[0] * s_20 - up[0] * s_10;
        tmp80[1] = v580[1] * s_20 - up[1] * s_10;
        tmp80[2] = v580[2] * s_20 - up[2] * s_10;
        tmp80[3] = v580[3] * s_20 - up[3] * s_10;

        if (s1 >= 2) {
            f32 off_scale = 0.046875f * (*(f32 *)(a1 + 0x10));
            f32 d0 = fwd[0] * off_scale;
            f32 d1 = fwd[1] * off_scale;
            f32 d2 = fwd[2] * off_scale;
            f32 d3 = fwd[3] * off_scale;
            tmp80[0] = a3[0] + tmp80[0];
            tmp80[1] = a3[1] + tmp80[1];
            tmp80[2] = a3[2] + tmp80[2];
            tmp80[3] = a3[3] + tmp80[3];
            pts[0][0] = tmp80[0] + d0;
            pts[0][1] = tmp80[1] + d1;
            pts[0][2] = tmp80[2] + d2;
            pts[0][3] = tmp80[3] + d3;
            pts[1][0] = tmp80[0] - d0;
            pts[1][1] = tmp80[1] - d1;
            pts[1][2] = tmp80[2] - d2;
            pts[1][3] = tmp80[3] - d3;
        } else {
            tmp80[0] = a3[0] + tmp80[0];
            tmp80[1] = a3[1] + tmp80[1];
            tmp80[2] = a3[2] + tmp80[2];
            tmp80[3] = a3[3] + tmp80[3];
            s3[s0 * 2 + 0xE1] = 1;
        }

        f4 = *(f32 *)(s3 + s0 * 4 + 0x550);
        if (f4 > 0.0f) {
            f32 f1 = (6.2831855f * a3[0]) / 0.04375f;
            f32 f0 = (6.2831855f * a3[2]) / 0.04375f;
            s32 idx = ((s32)(2607.5945f * (f1 + f0))) & 0x3FFF;
            f32 sinv = ((const f32 *)GP32(0x954))[idx];
            f20 = ((1.0f + sinv) / 2.0f) * (0.0125f * f4);
        }

        for (s2 = 0; s2 < s1; s2++) {
            f32 nrm_out[4] __attribute__((aligned(16)));
            u16 **ppoly = (u16 **)(s3 + s0 * 8 + s2 * 4 + 0xB0);
            f32 h = track_query_ground(ppoly, pts[s2], nrm_out);
            nrm_out[3] = 0.0f;
            h += f20;
            if (*ppoly != NULL && (h - pts[s2][1]) < 0.125f) {
                u8 *dst = s3 + s2 * 0x40 + s0 * 0x10;
                *(f32 *)(dst + 0x1A0) = pts[s2][0];
                *(f32 *)(dst + 0x1A4) = h;
                *(f32 *)(dst + 0x1A8) = pts[s2][2];
                *(f32 *)(dst + 0x1AC) = 1.0f;
                *(u128 *)(dst + 0x120) = *(u128 *)nrm_out;
                hit[s2] = 1;
                s4 = s0;
            } else {
                hit[s2] = 0;
            }
            s3[s0 * 2 + s2 + 0xE0] = 0;
        }

        if (s1 >= 2) {
            if (hit[1] == 1 && hit[0] == 1) {
                wheel_ok[s0] = 1;
            } else if (hit[0] == 0 && hit[1] == 1) {
                u8 *a2p = s3 + s0 * 8;
                u8 *a0p = s3 + s0 * 0x10;
                *(u32 *)(a2p + 0xB0) = *(u32 *)(a2p + 0xB4);
                *(f32 *)(a0p + 0x1A4) = *(f32 *)(a0p + 0x1E4);
                *(f32 *)(a0p + 0x1A0) = *(f32 *)(a0p + 0x1E0);
                *(f32 *)(a0p + 0x1A8) = *(f32 *)(a0p + 0x1E8);
                *(f32 *)(a0p + 0x1AC) = 1.0f;
                *(u128 *)(a0p + 0x120) = *(u128 *)(a0p + 0x160);
                wheel_ok[s0] = 1;
            } else if (hit[1] == 0 && hit[0] == 1) {
                u8 *a2p = s3 + s0 * 8;
                u8 *a0p = s3 + s0 * 0x10;
                *(u32 *)(a2p + 0xB4) = *(u32 *)(a2p + 0xB0);
                *(f32 *)(a0p + 0x1E4) = *(f32 *)(a0p + 0x1A4);
                *(f32 *)(a0p + 0x1E0) = *(f32 *)(a0p + 0x1A0);
                *(f32 *)(a0p + 0x1E8) = *(f32 *)(a0p + 0x1A8);
                *(f32 *)(a0p + 0x1EC) = 1.0f;
                *(u128 *)(a0p + 0x160) = *(u128 *)(a0p + 0x120);
                wheel_ok[s0] = 1;
            } else {
                wheel_ok[s0] = 0;
            }
        } else {
            wheel_ok[s0] = (hit[0] == 1) ? 1 : 0;
        }
    }

    {
        u8 *src8 = s3 + s4 * 8;
        u8 *src16 = s3 + s4 * 0x10;
        for (s0 = 0; s0 < 4; s0++) {
            if (wheel_ok[s0] == 0) {
                u8 *dst8 = s3 + s0 * 8;
                u8 *dst16 = s3 + s0 * 0x10;
                *(u32 *)(dst8 + 0xB0) = *(u32 *)(src8 + 0xB0);
                *(u128 *)(dst16 + 0x1A0) = *(u128 *)(src16 + 0x1A0);
                *(u128 *)(dst16 + 0x120) = *(u128 *)(src16 + 0x120);
                if (s3[s0 * 2 + 0xE1] == 0) {
                    *(u32 *)(dst8 + 0xB4) = *(u32 *)(dst8 + 0xB0);
                    *(u128 *)(dst16 + 0x1E0) = *(u128 *)(dst16 + 0x1A0);
                    *(u128 *)(dst16 + 0x160) = *(u128 *)(dst16 + 0x120);
                }
            }
        }
    }
}
