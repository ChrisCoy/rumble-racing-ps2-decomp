/* @orig func_00148760 0x00148760 */
#include "ps2types.h"

/*
 * func_00148760:
 * Updates motion / transformation physics state for an object or camera.
 * Integrates rotational and linear velocity, computes distance/magnitude of
 * displacement, resets / clamps steering & force fields, and transforms the
 * object offset using a 4x4 matrix into state at offset 0x100.
 *
 * Note on COP2 / VU0 instructions:
 * The function uses VU0 / COP2 vector operations (lqc2, sqc2, vadd, vsub,
 * vmulbc, vopmula, vopmsub, vmulabc, vmaddabc, vmaddbc). Here, vector math
 * and 128-bit loads/stores are expressed in standard C via vector types and
 * helper structures.
 */

typedef struct Vec4 {
    f32 x, y, z, w;
} Vec4;

typedef struct Matrix4x4 {
    Vec4 row0;
    Vec4 row1;
    Vec4 row2;
    Vec4 row3;
} Matrix4x4;

static inline f32 r5900_sqrtf(f32 x) {
    return sqrtf(x);
}

/* Applies the rotation vector `rot` (x,y,z) to the 3x3 basis at `matrix`. */
extern void math_mat3_rotate_vec(void *matrix, const Vec4 *rot);


void phys_body_integrate(f32 dt, void *obj)
{
    u8 *base = (u8 *)obj;
    u32 flags = *(u32 *)(base + 0x144);

    if ((flags & 0x40000000) != 0) {
        return;
    }

    if ((flags & 1) == 0) {
        Vec4 *pos = (Vec4 *)(base + 0xd0);

        if ((flags & 0x1000000) != 0) {
            Vec4 *p40 = (Vec4 *)(base + 0x40);
            pos->x += p40->x;
            pos->y += p40->y;
            pos->z += p40->z;
            pos->w += p40->w;

            p40->x = 0.0f;
            p40->y = 0.0f;
            p40->z = 0.0f;
            p40->w = 0.0f;

            *(u32 *)(base + 0x144) &= ~0x1000000;
        }

        Vec4 v80 = *(Vec4 *)(base + 0x80);
        Vec4 angVelDt __attribute__((aligned(16)));
        angVelDt.x = v80.x * dt;
        angVelDt.y = v80.y * dt;
        angVelDt.z = v80.z * dt;
        angVelDt.w = v80.w * dt;

        math_mat3_rotate_vec(base + 0xa0, &angVelDt);

        Vec4 diff;
        Vec4 target = *(Vec4 *)(base + 0x100);
        diff.x = target.x - pos->x;
        diff.y = target.y - pos->y;
        diff.z = target.z - pos->z;
        diff.w = target.w - pos->w;

        /* Cross product / outer product (vopmula, vopmsub) */
        Vec4 cross;
        cross.x = diff.y * angVelDt.z - diff.z * angVelDt.y;
        cross.y = diff.z * angVelDt.x - diff.x * angVelDt.z;
        cross.z = diff.x * angVelDt.y - diff.y * angVelDt.x;
        cross.w = 0.0f;

        pos->x += cross.x;
        pos->y += cross.y;
        pos->z += cross.z;
        pos->w += cross.w;

        Vec4 v60 = *(Vec4 *)(base + 0x60);
        Vec4 linVelDt;
        linVelDt.x = v60.x * dt;
        linVelDt.y = v60.y * dt;
        linVelDt.z = v60.z * dt;
        linVelDt.w = v60.w * dt;

        f32 distSq = linVelDt.x * linVelDt.x +
                     linVelDt.y * linVelDt.y +
                     linVelDt.z * linVelDt.z +
                     linVelDt.w * linVelDt.w;
        *(f32 *)(base + 0x168) += r5900_sqrtf(distSq);

        pos->x += linVelDt.x;
        pos->y += linVelDt.y;
        pos->z += linVelDt.z;
        pos->w += linVelDt.w;
    }

    if (*(f32 *)(base + 0x8c) != 0.0f) {
        *(f32 *)(base + 0x8c) = 0.0f;
    }
    if (*(f32 *)(base + 0x6c) != 0.0f) {
        *(f32 *)(base + 0x6c) = 0.0f;
    }
    if (*(f32 *)(base + 0xac) != 0.0f) {
        *(f32 *)(base + 0xac) = 0.0f;
    }
    if (*(f32 *)(base + 0xbc) != 0.0f) {
        *(f32 *)(base + 0xbc) = 0.0f;
    }
    if (*(f32 *)(base + 0xcc) != 0.0f) {
        *(f32 *)(base + 0xcc) = 0.0f;
    }
    if (*(f32 *)(base + 0xdc) != 1.0f) {
        *(f32 *)(base + 0xdc) = 1.0f;
    }

    Vec4 *e0 = (Vec4 *)(base + 0xe0);
    Vec4 *f0 = (Vec4 *)(base + 0xf0);
    Vec4 offset;
    offset.x = e0->x + f0->x;
    offset.y = e0->y + f0->y;
    offset.z = e0->z + f0->z;
    offset.w = 1.0f;

    Vec4 *m0 = (Vec4 *)(base + 0xa0);
    Vec4 *m1 = (Vec4 *)(base + 0xb0);
    Vec4 *m2 = (Vec4 *)(base + 0xc0);
    Vec4 *m3 = (Vec4 *)(base + 0xd0);

    Vec4 result;
    result.x = m0->x * offset.x + m1->x * offset.y + m2->x * offset.z + m3->x * offset.w;
    result.y = m0->y * offset.x + m1->y * offset.y + m2->y * offset.z + m3->y * offset.w;
    result.z = m0->z * offset.x + m1->z * offset.y + m2->z * offset.z + m3->z * offset.w;
    result.w = m0->w * offset.x + m1->w * offset.y + m2->w * offset.z + m3->w * offset.w;

    *(Vec4 *)(base + 0x100) = result;
}
