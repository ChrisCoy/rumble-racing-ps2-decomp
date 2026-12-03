/* @orig func_001CCEC0 0x001CCEC0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void math_euler_to_matrix(f32, f32, f32, void *);
extern void gs_ot_select_layer(s32);
extern void gs_ot_set_mode(u8, f32);
extern void render_obj_draw_with_fx(void *, void *);

/*
 * Global variables / pointers
 * gp - 0x3c00: D_001CCEC0_gp_3c00 (likely main game / vehicle manager state pointer)
 * gp - 0x3c40: D_001CCEC0_gp_3c40 (vector array indexed by param_1)
 * gp - 0x6648: D_001CCEC0_gp_6648 (pointer to pointer to camera/view structure)
 */
extern u8 *D_002BA860; /* gp - 0x3c00 */
extern u8  D_002BA820[]; /* gp - 0x3c40 */
extern u8 **D_002B7E18; /* gp - 0x6648 */

typedef struct Vector4 {
    f32 x, y, z, w;
} Vector4;

/*
 * func_001CCEC0
 *
 * Updates vehicle/camera transformation and scales based on distance/depth.
 * Uses COP2 / VU0 macro instructions (lqc2, vmul, vmadd, sqc2) for 3D matrix-vector math.
 */
void team_marker_draw_one(s32 param_1, u8 *param_2)
{
    u8 *state;
    u8 *viewTarget;
    f32 scale;
    f32 temp_f1;
    Vector4 vTemp __attribute__((aligned(16)));
    Vector4 *srcVec;
    Vector4 *dstVec;

    state = (u8 *)GP32(-0x3C00);
    if (*(s32 *)(state + 0xa0) == 0) {
        return;
    }

    /* Copy a 16-byte vector from global table to state + 0x120 */
    srcVec = (Vector4 *)((u8 *)(ps2_gp - 0x3C40) + param_1 * 16);
    dstVec = (Vector4 *)(state + 0x120);
    *dstVec = *srcVec;

    viewTarget = **(u8 ***)((u8 *)GP32(-0x6648) + 4);

    /* func_00121780(state->float_160, 0.0f, 0.0f, state + 0x10) */
    math_euler_to_matrix(*(f32 *)(state + 0x160), 0.0f, 0.0f, state + 0x10);

    /*
     * Matrix-vector multiplication using VU0 / COP2:
     * Transform (param_2 + 0x40) by matrix at (viewTarget + 0x140).
     * Output vector stored at sp + 0x50.
     */
    ps2_vmul_mat4x4_v4((f32 *)&vTemp, (const f32 *)(viewTarget + 0x140), (const f32 *)(param_2 + 0x40));

    /*
     * Calculate scale factor based on transformed z/w:
     * temp_f1 = ((vTemp.w - 4.0f) * 2.0f) / 26.0f + 1.0f;
     * clamped to [1.0f, 3.0f].
     */
    temp_f1 = ((vTemp.w - 4.0f) * 2.0f) / 26.0f + 1.0f;
    scale = 3.0f;
    if (temp_f1 < 1.0f) {
        scale = 1.0f;
    } else if (temp_f1 <= 3.0f) {
        scale = temp_f1;
    }

    /* Scale state matrices */
    vTemp.x = scale;
    vTemp.y = scale;
    vTemp.z = scale;
    vTemp.w = 0.0f;

    for (int row = 0; row < 3; row++) {
        f32 *r = (f32 *)(state + 0x10 + row * 0x10);
        r[0] *= vTemp.x;
        r[1] *= vTemp.y;
        r[2] *= vTemp.z;
        r[3] *= vTemp.w;
    }

    *(f32 *)(state + 0x7c) = scale;

    /* Copy 16-byte vector from param_2 + 0x40 to state + 0x40 */
    *(Vector4 *)(state + 0x40) = *(Vector4 *)(param_2 + 0x40);

    /* Adjust y position by offset from param_2->substruct->y + 0.15f */
    *(f32 *)(state + 0x44) += *(f32 *)(*(u8 **)(param_2 + 0x70) + 0x44) + 0.15f;

    gs_ot_select_layer(0);
    gs_ot_set_mode(2, 0.0f);
    render_obj_draw_with_fx(state + 0x10, viewTarget);
}
