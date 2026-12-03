/* @orig func_0013DD00 0x0013DD00 */
#include "ps2types.h"

extern void math_euler_to_matrix(f32 f12, f32 f13, f32 f14, void *dst); /* func_00121780 */

static inline void mul_mat4_vec4(f32 *dst, const f32 *m, const f32 *v) {
    f32 x = v[0], y = v[1], z = v[2], w = v[3];
    dst[0] = m[0] * x + m[4] * y + m[8]  * z + m[12] * w;
    dst[1] = m[1] * x + m[5] * y + m[9]  * z + m[13] * w;
    dst[2] = m[2] * x + m[6] * y + m[10] * z + m[14] * w;
    dst[3] = m[3] * x + m[7] * y + m[11] * z + m[15] * w;
}

static inline void copy_mat4(void *dst, const void *src) {
    u128 *d = (u128 *)dst;
    const u128 *s = (const u128 *)src;
    d[0] = s[0];
    d[1] = s[1];
    d[2] = s[2];
    d[3] = s[3];
}

void car_mesh_update_base(f32 f12, u8 *a0, u8 *a1) {
    u8 *s3 = a0;
    u8 *s2 = a1;
    f32 f20 = f12;
    u8 *t1 = *(u8 **)(s3 + 0x14);
    u8 *t0 = *(u8 **)(s3 + 0x0C);
    u8 *dst0 = *(u8 **)t1;
    s32 s1;

    copy_mat4(dst0, t0 + 0xA0);

    for (s1 = 0; s1 < 4; s1++) {
        f32 spd = __builtin_fabsf(*(f32 *)(s3 + s1 * 4 + 0x750));
        u32 val;
        if (spd > 25.132742f) { /* 0x41c90fdb */
            val = *(u32 *)(s2 + (s1 >> 1) * 4 + 0x5C8);
        } else {
            val = *(u32 *)(s2 + (s1 >> 1) * 4 + 0x5C0);
        }
        *(u32 *)(s2 + s1 * 0x90 + 0x3F0) = val;
    }

    for (s1 = 0; s1 < 4; s1++) {
        f32 *dst = (f32 *)(s3 + s1 * 0x40 + 0x580);
        ps2_vmul_mat4x4(dst, (const f32 *)(s3 + 0xA60), (const f32 *)(s3 + s1 * 0x40 + 0x480));
        copy_mat4(s2 + s1 * 0x90 + 0x380, dst);
    }

    if (*(u32 *)(s2 + 0x2D0) != 0) {
        const f32 *v1 = (const f32 *)(s3 + 0x670);
        const f32 *a1p = (const f32 *)(s3 + 0x630);
        f32 diff[4];
        f32 *mid = (f32 *)(s2 + 0x290);
        f32 *ax0 = (f32 *)(s2 + 0x260);
        f32 *ax1 = (f32 *)(s2 + 0x270);
        f32 *ax2 = (f32 *)(s2 + 0x280);
        f32 lsq, inv, sc;

        diff[0] = v1[0] - a1p[0];
        diff[1] = v1[1] - a1p[1];
        diff[2] = v1[2] - a1p[2];
        diff[3] = v1[3] - a1p[3];

        mid[0] = a1p[0] + diff[0] * 0.5f;
        mid[1] = a1p[1] + diff[1] * 0.5f;
        mid[2] = a1p[2] + diff[2] * 0.5f;
        mid[3] = a1p[3] + diff[3] * 0.5f;

        lsq = diff[0] * diff[0] + diff[1] * diff[1] + diff[2] * diff[2] + diff[3] * diff[3];
        inv = ps2_rsqrt_div_rz(1.0f, lsq);
        ax0[0] = diff[0] * inv;
        ax0[1] = diff[1] * inv;
        ax0[2] = diff[2] * inv;
        ax0[3] = diff[3] * inv;

        *(u128 *)ax2 = *(const u128 *)(*(u8 **)(s3 + 0x0C) + 0xC0);

        ax1[0] = ax2[1] * ax0[2] - ax2[2] * ax0[1];
        ax1[1] = ax2[2] * ax0[0] - ax2[0] * ax0[2];
        ax1[2] = ax2[0] * ax0[1] - ax2[1] * ax0[0];
        ax1[3] = 0.0f;

        sc = *(f32 *)(s2 + 0xA0);
        ax0[0] *= sc; ax0[1] *= sc; ax0[2] *= sc; ax0[3] *= sc;
        sc = *(f32 *)(s2 + 0xA4);
        ax1[0] *= sc; ax1[1] *= sc; ax1[2] *= sc; ax1[3] *= sc;
        sc = *(f32 *)(s2 + 0xA8);
        ax2[0] *= sc; ax2[1] *= sc; ax2[2] *= sc; ax2[3] *= sc;
    }

    if (*(u32 *)(s2 + 0x360) != 0) {
        const f32 *v1 = (const f32 *)(s3 + 0x5F0);
        const f32 *a1p = (const f32 *)(s3 + 0x5B0);
        f32 diff[4];
        f32 *mid = (f32 *)(s2 + 0x320);
        f32 *ax0 = (f32 *)(s2 + 0x2F0);
        f32 *ax1 = (f32 *)(s2 + 0x300);
        f32 *ax2 = (f32 *)(s2 + 0x310);
        f32 lsq, inv, sc;

        diff[0] = v1[0] - a1p[0];
        diff[1] = v1[1] - a1p[1];
        diff[2] = v1[2] - a1p[2];
        diff[3] = v1[3] - a1p[3];

        mid[0] = a1p[0] + diff[0] * 0.5f;
        mid[1] = a1p[1] + diff[1] * 0.5f;
        mid[2] = a1p[2] + diff[2] * 0.5f;
        mid[3] = a1p[3] + diff[3] * 0.5f;

        lsq = diff[0] * diff[0] + diff[1] * diff[1] + diff[2] * diff[2] + diff[3] * diff[3];
        inv = ps2_rsqrt_div_rz(1.0f, lsq);
        ax0[0] = diff[0] * inv;
        ax0[1] = diff[1] * inv;
        ax0[2] = diff[2] * inv;
        ax0[3] = diff[3] * inv;

        *(u128 *)ax2 = *(const u128 *)(*(u8 **)(s3 + 0x0C) + 0xC0);

        ax1[0] = ax2[1] * ax0[2] - ax2[2] * ax0[1];
        ax1[1] = ax2[2] * ax0[0] - ax2[0] * ax0[2];
        ax1[2] = ax2[0] * ax0[1] - ax2[1] * ax0[0];
        ax1[3] = 0.0f;

        sc = *(f32 *)(s2 + 0xA0);
        ax0[0] *= sc; ax0[1] *= sc; ax0[2] *= sc; ax0[3] *= sc;
        sc = *(f32 *)(s2 + 0xA4);
        ax1[0] *= sc; ax1[1] *= sc; ax1[2] *= sc; ax1[3] *= sc;
        sc = *(f32 *)(s2 + 0xA8);
        ax2[0] *= sc; ax2[1] *= sc; ax2[2] *= sc; ax2[3] *= sc;
    }

    if (*(u32 *)(s2 + 0x1B0) != 0) {
        copy_mat4(s2 + 0xB0, *(u8 **)(s3 + 0x0C) + 0xA0);
    }

    if (*(u32 *)(s2 + 0x1B0) != 0) {
        f32 rot_mat[16] __attribute__((aligned(16)));
        f32 res_mat[16] __attribute__((aligned(16)));
        u8 *a0p = *(u8 **)(s3 + 0x9D0);
        if (a0p != NULL) {
            u8 *sub7c = *(u8 **)(s3 + 0x7C);
            const f32 *sin_tbl = (const f32 *)GP32(0x954);
            f32 f3 = (*(f32 *)(s3 + 0x140)) / (*(f32 *)(sub7c + 4));
            f32 f1 = 24.190264f + 17.592920f * f3; /* 0x41c185a9, 0x418cbe4d */
            f32 phase = GPF32(-0x700) * f1;
            s32 idx1 = ((s32)(2607.5945f * phase)) & 0x3FFF;
            s32 idx2 = (((s32)(2607.5945f * (2.6600001f * phase))) + 4096) & 0x3FFF;
            f32 s1v = sin_tbl[idx1];
            f32 s2v = sin_tbl[idx2];
            u32 mode = *(u32 *)(a0p + 0x10);
            if (mode == 1) {
                f32 ang = 0.0044879895f * (s1v * s2v); /* 0x3b930ffc */
                math_euler_to_matrix(0.0f, ang, ang, rot_mat);
            } else if (mode == 2) {
                f32 ang = 0.057119869f * (s1v * s2v); /* 0x3d69f686 */
                math_euler_to_matrix(ang, ang, ang, rot_mat);
            } else {
                math_euler_to_matrix(0.0f, 0.0f, 0.0f, rot_mat);
            }
        } else {
            math_euler_to_matrix(0.0f, 0.0f, 0.0f, rot_mat);
        }
        *(u128 *)(rot_mat + 12) = *(const u128 *)(s2 + 0x90);
        ps2_vmul_mat4x4(res_mat, (const f32 *)(*(u8 **)(s3 + 0x0C) + 0xA0), rot_mat);
        copy_mat4(s2 + 0x140, res_mat);
    }

    {
        u8 *obj0 = *(u8 **)s2;
        u8 *sub10 = *(u8 **)(s3 + 0x10);
        mul_mat4_vec4((f32 *)(obj0 + 0x40), (const f32 *)obj0, (const f32 *)(*(u8 **)(obj0 + 0x70) + 0x50));
        *(u128 *)(obj0 + 0x50) = *(const u128 *)(sub10 + 0x120);
        *(f32 *)(obj0 + 0x60) = *(f32 *)(sub10 + 0x78);
    }

    for (s1 = 0; s1 < 4; s1++) {
        u8 *w = s2 + s1 * 0x90;
        u8 *s3w = s3 + s1 * 0x40;
        mul_mat4_vec4((f32 *)(w + 0x3C0), (const f32 *)(w + 0x380), (const f32 *)(*(u8 **)(w + 0x3F0) + 0x50));
        *(u128 *)(w + 0x3D0) = *(const u128 *)(s3w + 0x7E0);
        *(f32 *)(w + 0x3E0) = *(f32 *)(s3w + 0x804);
    }

    {
        u8 *cb = *(u8 **)(s2 + 0x5D0);
        if (cb != NULL) {
            void (*fn)(f32, void *, void *) = *(void (**)(f32, void *, void *))(cb + 4);
            fn(f20, s3, cb);
        }
    }
}
