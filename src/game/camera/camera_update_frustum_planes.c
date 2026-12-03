/* @orig func_00155B60 0x00155B60 */
#include "ps2types.h"

extern void math_mat3_transpose(const f32 *src, f32 *dst); /* func_00121EB0 */

/* Builds world-space camera frustum planes (6 planes at s1+0x4f0) and eye/near points. */
/* VU0 microprogram 0x318 (rigid inverse): MOVE/MR32 lanes are bit copies, ADD vf0 + x lanes (out[1], out[2],
 * out[6], out[8]) normalise the value (denormals -> 0, -0 -> +0). */
static void vinv_mat4x4_318(f32 *dst, const f32 *src) {
    const f32 z = 0.0f;
    f32 out[16];
    f32 nx = z - src[12];
    f32 ny = z - src[13];
    f32 nz = z - src[14];
    out[0]  = src[0];     out[1]  = z + src[4]; out[2]  = z + src[8]; out[3]  = src[3];
    out[4]  = src[1];     out[5]  = src[5];     out[6]  = z + src[9]; out[7]  = src[7];
    out[8]  = z + src[2]; out[9]  = src[6];     out[10] = src[10];    out[11] = src[11];
    out[12] = out[0] * nx + out[4] * ny + out[8]  * nz;
    out[13] = out[1] * nx + out[5] * ny + out[9]  * nz;
    out[14] = out[2] * nx + out[6] * ny + out[10] * nz;
    out[15] = 1.0f;
    for (int i = 0; i < 16; i++) dst[i] = out[i];
}

void camera_update_frustum_planes(void *cam_arg, const f32 *scale_arg) {
    u8 *s1 = (u8 *)cam_arg;
    /* the original reads the scale vector with lqc2, which ignores the low four address bits */
    const f32 *s0 = scale_arg ? (const f32 *)((u32)scale_arg & ~15u) : NULL;
    f32 inv[16];
    f32 m[16];
    f32 planes[6][4];
    s32 i;

    if (scale_arg == NULL) {
        vinv_mat4x4_318(inv, (const f32 *)(s1 + 0x3c0));
    } else {
        f32 tmp[16];
        const f32 *src = (const f32 *)(s1 + 0x3c0);
        f32 sx2 = s0[0] * s0[0];
        f32 sy2 = s0[1] * s0[1];
        f32 sz2 = s0[2] * s0[2];
        for (i = 0; i < 4; i++) {
            tmp[0  + i] = src[0  + i] * sx2;
            tmp[4  + i] = src[4  + i] * sy2;
            tmp[8  + i] = src[8  + i] * sz2;
            tmp[12 + i] = src[12 + i];
        }
        ps2_vinv_mat4x4(inv, tmp);
    }

    ps2_vmul_mat4x4(m, inv, (const f32 *)(s1 + 0x2c0));

    {
        f32 near_z = *(f32 *)(s1 + 0x4ac);
        f32 *p550 = (f32 *)(s1 + 0x550);
        p550[0] = m[8]  * near_z + m[12];
        p550[1] = m[9]  * near_z + m[13];
        p550[2] = m[10] * near_z + m[14];
        p550[3] = m[11] * near_z + m[15];
    }

    *(u128 *)(s1 + 0x560) = (u128){ 0, 0 };
    *(u128 *)(s1 + 0x5a0) = *(u128 *)(m + 12);
    *(u128 *)(s1 + 0x590) = *(u128 *)(m + 12);
    *(u128 *)(s1 + 0x580) = *(u128 *)(m + 12);
    *(u128 *)(s1 + 0x570) = *(u128 *)(m + 12);

    planes[0][0] = 0.0f;                 planes[0][1] = 0.0f;                 planes[0][2] = 1.0f;                 planes[0][3] = 1.0f;
    planes[1][0] = 0.0f;                 planes[1][1] = 0.0f;                 planes[1][2] = 0.0f;                 planes[1][3] = 0.0f;
    planes[2][0] = 0.0f;                 planes[2][1] =  *(f32 *)(s1 + 0x4dc); planes[2][2] = *(f32 *)(s1 + 0x4d8); planes[2][3] = 1.0f;
    planes[3][0] = 0.0f;                 planes[3][1] = -*(f32 *)(s1 + 0x4dc); planes[3][2] = *(f32 *)(s1 + 0x4d8); planes[3][3] = 1.0f;
    planes[4][0] =  *(f32 *)(s1 + 0x4d4); planes[4][1] = 0.0f;                 planes[4][2] = *(f32 *)(s1 + 0x4d0); planes[4][3] = 1.0f;
    planes[5][0] = -*(f32 *)(s1 + 0x4d4); planes[5][1] = 0.0f;                 planes[5][2] = *(f32 *)(s1 + 0x4d0); planes[5][3] = 1.0f;

    {
        f32 m2[16];
        const f32 *xf = m;
        f32 *dst = (f32 *)(s1 + 0x4f0);
        if (scale_arg != NULL) {
            math_mat3_transpose((const f32 *)(s1 + 0x3c0), m2);
            ps2_vmul_mat4x4(m2, m2, (const f32 *)(s1 + 0x2c0));
            xf = m2;
        }
        for (i = 0; i < 6; i++) {
            const f32 *v = planes[i];
            f32 *o = dst + i * 4;
            o[0] = xf[0] * v[0] + xf[4] * v[1] + xf[8]  * v[2];
            o[1] = xf[1] * v[0] + xf[5] * v[1] + xf[9]  * v[2];
            o[2] = xf[2] * v[0] + xf[6] * v[1] + xf[10] * v[2];
            o[3] = v[3];
        }
    }
}
