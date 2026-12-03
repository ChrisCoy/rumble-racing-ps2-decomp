/* @orig func_00172800 0x00172800 */
#include "ps2types.h"

extern s32 math_rand_next_a(void);

typedef struct Vector4 {
    f32 x, y, z, w;
} Vector4;

typedef struct Matrix4x4 {
    Vector4 row[4];
} Matrix4x4;

/*
 * func_00172800:
 * Initializes particle / effect instance parameters from a parent configuration.
 * Copies vector/position data, calculates initial position (optionally transformed
 * by matrix if present and flag 0x10 is set), and adds jitter/perturbation based on
 * a pseudo-random float generator if amplitude at offset 0x70 is non-zero.
 *
 * Note: R5900 COP2 vector operations (lqc2, vmulabc, vmaddabc, vmaddbc, sqc2) or 
 * quadword loads/stores (lq/sq) are used in the original binary for 128-bit vector copies
 * and 3D vector-matrix transformation.
 */
void fx_particle_spawn_item(u8 *src, u8 *dst, Vector4 *srcVec)
{
    dst[0x28] = 0;
    *(u32 *)(dst + 0x38) = 0;

    /* Copy initial 16-byte vector at srcVec to dst + 0x10 */
    *(Vector4 *)(dst + 0x10) = *srcVec;

    u32 index = dst[0x28];
    *(f32 *)(dst + 0x2C) = *(f32 *)(src + 0x1C + index * 4);
    *(f32 *)(dst + 0x30) = *(f32 *)(src + 0x28 + index * 4);
    *(f32 *)(dst + 0x34) = *(f32 *)(src + 0x34 + index * 4);
    *(u32 *)(dst + 0x24) = 0;
    *(f32 *)(dst + 0x20) = *(f32 *)(src + 0x10);

    /* Check flags at offset 0x68 */
    if ((*(u32 *)(src + 0x68) & 0x80000000) == 0) {
        return;
    }

    Matrix4x4 *mat = *(Matrix4x4 **)(src + 0xA0);
    Vector4 *srcPos = (Vector4 *)(src + 0x80);
    Vector4 *dstPos = (Vector4 *)(dst + 0x40);

    if (mat == NULL || (*(u32 *)(src + 0x68) & 0x10) == 0) {
        *dstPos = *srcPos;
    } else {
        /* Rotate only (rows 0-2); w is copied through (vmove.w) */
        f32 x = srcPos->x;
        f32 y = srcPos->y;
        f32 z = srcPos->z;

        dstPos->x = mat->row[0].x * x + mat->row[1].x * y + mat->row[2].x * z;
        dstPos->y = mat->row[0].y * x + mat->row[1].y * y + mat->row[2].y * z;
        dstPos->z = mat->row[0].z * x + mat->row[1].z * y + mat->row[2].z * z;
        dstPos->w = srcPos->w;
    }

    f32 jitterScale = *(f32 *)(src + 0x70);
    if (jitterScale != 0.0f) {
        union {
            u32 u;
            f32 f;
        } rand_conv;

        /* Axis 0 (X) perturbation: rand in [-1.0, 1.0) scaled by jitterScale */
        u32 r0 = (u32)math_rand_next_a();
        rand_conv.u = ((r0 << 9) >> 9) | 0x3F800000;
        dstPos->x += jitterScale * (1.0f - (rand_conv.f - 1.0f) * 2.0f);

        /* Axis 1 (Y) perturbation */
        u32 r1 = (u32)math_rand_next_a();
        rand_conv.u = ((r1 << 9) >> 9) | 0x3F800000;
        dstPos->y += jitterScale * (1.0f - (rand_conv.f - 1.0f) * 2.0f);

        /* Axis 2 (Z) perturbation */
        u32 r2 = (u32)math_rand_next_a();
        rand_conv.u = ((r2 << 9) >> 9) | 0x3F800000;
        dstPos->z += jitterScale * (1.0f - (rand_conv.f - 1.0f) * 2.0f);
    }
}
