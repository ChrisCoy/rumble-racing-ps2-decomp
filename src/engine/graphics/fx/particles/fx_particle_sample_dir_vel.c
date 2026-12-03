/* @orig func_00130F30 0x00130F30 */
#include "ps2types.h"

extern s32 math_rand_next_a(void); /* func_00127ED0 */

typedef struct Vector4 {
    f32 x, y, z, w;
} Vector4;

typedef struct Matrix4 {
    Vector4 row[4];
} Matrix4;

/*
 * func_00130F30:
 * Computes randomized particle/vector properties based on parameter bounds,
 * normalizes a base vector from param_2, scales and translates it by optional
 * offset and transformation matrix.
 */
void fx_particle_sample_dir_vel(void *param_1, void *param_2, Matrix4 *mat, Vector4 *offset, Vector4 *out_pos, Vector4 *out_vel)
{
    f32 f22, f20, f21, f2, f1, f0;
    u32 rand_val;
    Vector4 *src_vec;

    f22 = *(f32 *)((u8 *)param_1 + 0xa4);
    f20 = f22 - *(f32 *)((u8 *)param_1 + 0xa0);
    f2 = *(f32 *)((u8 *)param_1 + 0xac);
    f1 = *(f32 *)((u8 *)param_1 + 0xa8);
    f21 = f2 - f1;

    if (f20 > 0.0f) {
        rand_val = (u32)math_rand_next_a();
        union {
            u32 u;
            f32 f;
        } cvt;
        cvt.u = ((rand_val << 9) >> 9) | 0x3f800000;
        f0 = cvt.f - 1.0f;
        f22 = *(f32 *)((u8 *)param_1 + 0xa0) + (f20 * f0);
    }

    rand_val = (u32)math_rand_next_a();
    {
        union {
            u32 u;
            f32 f;
        } cvt;
        cvt.u = ((rand_val << 9) >> 9) | 0x3f800000;
        f1 = cvt.f - 1.0f;
    }

    if (*(u32 *)((u8 *)param_1 + 0xc) & 0x08000000) {
        f1 = ps2_sqrtf(f1);
    }

    if (f21 > 0.0f) {
        f0 = *(f32 *)((u8 *)param_1 + 0xa8) + (f21 * f1);
    } else {
        f0 = *(f32 *)((u8 *)param_1 + 0xac);
    }

    src_vec = *(Vector4 **)((u8 *)param_2 + 0x80);
    src_vec = (Vector4 *)((u8 *)src_vec + 0x30);

    *out_pos = *src_vec;

    {
        f32 lsq = out_pos->x * out_pos->x + out_pos->y * out_pos->y + out_pos->z * out_pos->z;
        f32 inv = (lsq > 0.0f) ? ps2_rsqrt_div_rz(1.0f, lsq) : 0.0f;
        f32 nx = out_pos->x * inv;
        f32 ny = out_pos->y * inv;
        f32 nz = out_pos->z * inv;
        out_pos->x += nx * f0;
        out_pos->y += ny * f0;
        out_pos->z += nz * f0;
        out_vel->x = nx * f22;
        out_vel->y = ny * f22;
        out_vel->z = nz * f22;
    }

    out_vel->w = 0.0f;

    if (offset != 0) {
        out_vel->x += offset->x;
        out_vel->y += offset->y;
        out_vel->z += offset->z;
    }

    if (mat != 0) {
        f32 t[4];
        ps2_vmul_mat3x4_v4(t, (const f32 *)mat, (const f32 *)out_pos);
        out_pos->x = t[0]; out_pos->y = t[1]; out_pos->z = t[2];
        ps2_vmul_mat3x4_v4(t, (const f32 *)mat, (const f32 *)out_vel);
        out_vel->x = t[0]; out_vel->y = t[1]; out_vel->z = t[2];
    }
}
