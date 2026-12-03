/* @orig func_00154E30 0x00154E30 */
#include "ps2types.h"
#include "game/camera.h"

/**
 * camera_set_model_matrix - multiply the 5 base camera matrices (+0x140..+0x240) by `model_mtx`.
 *
 * Stores the products into +0x000..+0x100 and saves `model_mtx` at cam->model_matrix (+0x3C0).
 * When `model_mtx` is NULL, copies the 5 base matrices unchanged and sets model_matrix to identity.
 * Defaults `cam` to g_camera ($gp+0x3B0) when NULL.
 * 21 callers.
 * @orig func_00154E30
 */
void camera_set_model_matrix(void *cam_arg, const f32 *model_mtx) {
    u8 *cam = (cam_arg != NULL) ? (u8 *)cam_arg : (u8 *)GP32(0x3B0);
    s32 i;
    if (model_mtx != NULL) {
        /* Copy model_mtx first: callers may pass a pointer overlapping the output matrices. */
        u128 m[4] __attribute__((aligned(16)));
        for (i = 0; i < 4; i++) {
            m[i] = ((const u128 *)model_mtx)[i];
        }
        ps2_vmul_mat4x4((f32 *)(cam + 0x000), (const f32 *)(cam + 0x140), (const f32 *)m);
        ps2_vmul_mat4x4((f32 *)(cam + 0x040), (const f32 *)(cam + 0x180), (const f32 *)m);
        ps2_vmul_mat4x4((f32 *)(cam + 0x080), (const f32 *)(cam + 0x1C0), (const f32 *)m);
        ps2_vmul_mat4x4((f32 *)(cam + 0x0C0), (const f32 *)(cam + 0x200), (const f32 *)m);
        ps2_vmul_mat4x4((f32 *)(cam + 0x100), (const f32 *)(cam + 0x240), (const f32 *)m);
        for (i = 0; i < 4; i++) {
            ((u128 *)(cam + 0x3C0))[i] = m[i];
        }
    } else {
        for (i = 0; i < 20; i++) {
            ((u128 *)(cam + 0x000))[i] = ((u128 *)(cam + 0x140))[i];
        }
        {
            f32 *id = (f32 *)(cam + 0x3C0);
            for (i = 0; i < 16; i++) id[i] = 0.0f;
            id[0] = 1.0f; id[5] = 1.0f; id[10] = 1.0f; id[15] = 1.0f;
        }
    }
}
