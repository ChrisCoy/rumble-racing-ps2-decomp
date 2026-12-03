/* @orig func_00164910 0x00164910 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void scene_select_view(s32 index);
extern void camera_rebuild(u8 *obj);

/*
 * External data / pointers
 */
extern u32* D_001F1CA0[];

typedef struct Vector4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} Vector4;

typedef struct TransformData {
    Vector4 v[4];
} TransformData;

/*
 * Target function: func_00164910
 *
 * Sets up transforms and offsets for an object/vehicle slot based on an index,
 * computes intermediate vector transformations with COP2/VU0, copies orientation/position
 * data into the active object buffer, and calls func_00154750.
 *
 * Note: Instructions between 0x164944 and 0x164974, and 0x1649fc and 0x164A18, represent
 * 128-bit quadword loads/stores (lq/sq) copying 4x 128-bit vectors (0x40 bytes)
 * from $s0 + 0x10 to $sp + 0x20, and from $sp + 0x20 to $a0 + 0x2c0.
 * Instructions at 0x1649a8-0x1649ec represent COP2 / VU0 vector operations:
 * lqc2, mtc2, vadd, vmadd, sqc2.
 */
void race_update_mirror_cam(s32 index, s32 arg1) {
    u8 *src;
    u8 *dst;
    TransformData stack_matrix;
    f32 f0, f1, f2;

    /* $v0 = *(0x001F1CA0 + index * 20) */
    src = (u8 *)D_001F1CA0[index * 5];

    scene_select_view(arg1); /* original moves $a1 -> $a0 */

    /* dst = *(*(GP(-0x6648)) + 4) */
    dst = **(u8 ***)(GP32(-0x6648) + 4);

    /* Copy 4 128-bit vectors (0x40 bytes) from src + 0x10 to stack_matrix */
    stack_matrix = *(TransformData *)(src + 0x10);

    /* Negate xyz of the 3rd vector (offset 0x40 - 0x20 = 0x20 relative to stack_matrix, or 0x40 on sp) */
    f0 = stack_matrix.v[2].x;
    f1 = stack_matrix.v[2].y;
    f2 = stack_matrix.v[2].z;

    stack_matrix.v[2].x = -f0;
    stack_matrix.v[2].y = -f1;
    stack_matrix.v[2].z = -f2;

    /*
     * VU0 / COP2 vector transform with factors 0.0f and 0x3df5c28f (0.12f).
     * In linear algebraic terms, it offsets vector 3 by vector 2 scaled by 0.12f:
     * v[3] = v[3] + 0.12f * v[2]
     */
    {
        /* VU0: vaddax ACC=v3; vmaddx v3 = ACC + v1*0.0 ; then v3 = v3 + v2*0.12 (all four lanes) */
        f32 *v1 = &stack_matrix.v[1].x, *v2 = &stack_matrix.v[2].x, *v3 = &stack_matrix.v[3].x;
        int k;
        for (k = 0; k < 4; k++) v3[k] = v3[k] + v1[k] * 0.0f;
        for (k = 0; k < 4; k++) v3[k] = v3[k] + v2[k] * 0.12f;
    }

    /* Copy field at 0xb4 to dst + 0x5bc */
    *(u32 *)(dst + 0x5bc) = *(u32 *)(src + 0xb4);

    /* Copy the modified 0x40-byte transform matrix to dst + 0x2c0 */
    *(TransformData *)(dst + 0x2c0) = stack_matrix;

    camera_rebuild(dst); /* $a0 still holds dst */
}
