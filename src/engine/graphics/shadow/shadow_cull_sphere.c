/* @orig func_001B5F40 0x001B5F40 */
#include "ps2types.h"

/*
 * Callee prototypes
 */
extern void dyn_shadow_adjust_splitscreen_range(f32 *src, f32 *dst);
extern s32 frustum_test_sphere(void *arg1, void *arg2, s32 arg3, f32 arg0);
extern f32 camera_depth_of_point(void *arg0, void *arg1);

/*
 * External globals
 */
extern void *g_scene_mgr; /* GP - 0x6648 */
extern void *D_001ED0E0; /* GP - 0x4610 */

/*
 * func_001B5F40
 *
 * Checks visibility/attenuation and computes sound/effect volume/intensity
 * based on distance and transformation matrix with VU0 macro instructions.
 *
 * Because this function uses VU0 vector instructions (lqc2, vmulax, vmadday,
 * vmaddz, vmaddw, sqc2) and R5900 quadword registers (sq/lq), we represent
 * the matrix transform and vector math cleanly in C, or via inline asm where
 * C cannot emit VU0 cop2 macro ops.
 */
s32 shadow_cull_sphere(f32 param_1, void *param_2, f32 *param_3, f32 *param_4, f32 *param_5, u8 *param_6)
{
    f32 stackVec[4];
    f32 fMin;
    f32 fMax;
    f32 dist;
    s32 result;

    /*
     * Matrix-vector multiplication using VU0 COP2:
     * Transforms vector param_4 by 4x4 matrix at param_2 + 0x180 into stackVec.
     */
    ps2_vmul_mat4x4_v4(stackVec, (const f32 *)((const u8 *)param_2 + 0x180), param_4);

    fMin = *(f32 *)(*(u32 *)((u8 *)g_scene_mgr + 4) + 0x1184);
    fMax = *(f32 *)(*(u32 *)((u8 *)g_scene_mgr + 4) + 0x1188);

    dyn_shadow_adjust_splitscreen_range(&fMin, &fMax);
    dist = camera_depth_of_point(param_2, param_4);

    if (dist <= fMax) {
        *param_6 = (u8)frustum_test_sphere( stackVec, param_2, 0, param_1);
        if (*param_6 != 1) {
            f32 refVal = *(f32 *)((u8 *)D_001ED0E0 + 0x50C);
            f32 diff = (param_3[1] - refVal) - param_4[1];
            f32 val = 70.0f - (diff * 70.0f);

            *param_5 = val;
            if (val < 0.0f) {
                *param_5 = 0.0f;
                return 0;
            }

            if (*param_5 > 70.0f) {
                *param_5 = 70.0f;
            }

            result = 1;
            if (dist >= fMin) {
                if (dist <= fMax) {
                    *param_5 = (*param_5 * (fMax - stackVec[2])) / (fMax - fMin);
                }
                result = 1;
            }
            return result;
        }
    }

    return 0;
}
