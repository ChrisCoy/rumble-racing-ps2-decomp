/* @orig func_001BD2E0 0x001BD2E0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern f32 fx_sun_calc_visibility(u8 *param_1, f32 *param_2); /* func_001BBCA0 */
extern void fx_sun_blit_zbuf_patch(void); /* func_001BB2E0 */

/*
 * External data references
 */
extern u8 *D_001ED120;
extern u32 *g_scene_mgr; /* D_001EB0A8 */
extern s32 D_001EF384;

/*
 * func_001BD2E0
 *
 * Performs VU0 macro-mode vector transformation of a position vector
 * through a 4x4 projection/view matrix, perspective divides x and y,
 * offsets them to screen space, and stores the resulting coordinates.
 */
void env_rt_render_overlay(void) {
    u8 *pData = D_001ED120;

    if (pData[0x1B80] != 0) {
        u32 *pObj = (u32 *)g_scene_mgr[1];
        s32 index = (s32)pObj[0x1194 / 4];
        u8 *matrixBase = (u8 *)pObj[0];
        u8 *target = &pData[index * 256 + 0x1980];
        f32 proj[4];
        f32 invW;
        s32 offsetIdx;

        /*
         * VU0 macro mode vector-matrix multiplication:
         *   lqc2   vf1, 0x140(matrixBase)
         *   lqc2   vf2, 0x150(matrixBase)
         *   lqc2   vf3, 0x160(matrixBase)
         *   lqc2   vf4, 0x170(matrixBase)
         *   lqc2   vf9, 0(pData)
         *   vmulax.xyzw  ACC, vf1, vf9
         *   vmadday.xyzw ACC, vf2, vf9
         *   vmaddaz.xyzw ACC, vf3, vf9
         *   vmaddw.xyzw  vf10, vf4, vf9
         *   sqc2   vf10, 0x10($sp)
         */
        ps2_vmul_mat4x4_v4(proj, (const f32 *)(matrixBase + 0x140), (const f32 *)pData);

        invW = 1.0f / proj[3];

        *(f32 *)(target + 0xB4) = *(f32 *)(matrixBase + 0x450) + (proj[0] * invW - *(f32 *)(matrixBase + 0x420));
        *(f32 *)(target + 0xB8) = *(f32 *)(matrixBase + 0x454) + (proj[1] * invW - *(f32 *)(matrixBase + 0x424));

        offsetIdx = 1 - (D_001EF384 & 1);
        *(f32 *)(target + offsetIdx * 4 + 0xBC) = fx_sun_calc_visibility(target, proj);

        fx_sun_blit_zbuf_patch();
    }
}
