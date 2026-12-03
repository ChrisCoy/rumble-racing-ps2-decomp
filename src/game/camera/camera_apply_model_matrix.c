#include "ps2types.h"
#include "game/camera.h"

/*
 * Multiplies the 4 base camera matrices (+0x140, +0x1C0, +0x200, +0x240) by
 * cam->model_matrix (+0x3C0) into the derived slots (+0x000, +0x080, +0x0C0, +0x100).
 * Uses g_camera ($gp+0x3B0) when `cam_arg` is NULL.
 */
void camera_apply_model_matrix(Camera *cam_arg)
{
    u8 *cam = (cam_arg != NULL) ? (u8 *)cam_arg : (u8 *)GP32(0x3b0);
    const f32 *model = (const f32 *)(cam + __builtin_offsetof(Camera, model_matrix));
    if (model != NULL) {
        ps2_vmul_mat4x4((f32 *)(cam + 0x000), (const f32 *)(cam + 0x140), model);
        ps2_vmul_mat4x4((f32 *)(cam + 0x080), (const f32 *)(cam + 0x1c0), model);
        ps2_vmul_mat4x4((f32 *)(cam + 0x0c0), (const f32 *)(cam + 0x200), model);
        ps2_vmul_mat4x4((f32 *)(cam + 0x100), (const f32 *)(cam + 0x240), model);
    } else {
        s32 i;
        for (i = 0; i < 4; i++) {
            ((u128 *)(cam + 0x000))[i] = ((u128 *)(cam + 0x140))[i];
        }
        for (i = 0; i < 4; i++) {
            ((u128 *)(cam + 0x080))[i] = ((u128 *)(cam + 0x1c0))[i];
        }
        for (i = 0; i < 4; i++) {
            ((u128 *)(cam + 0x0c0))[i] = ((u128 *)(cam + 0x200))[i];
        }
        for (i = 0; i < 4; i++) {
            ((u128 *)(cam + 0x100))[i] = ((u128 *)(cam + 0x240))[i];
        }
    }
}
