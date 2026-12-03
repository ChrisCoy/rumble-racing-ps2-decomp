/* @orig func_001550B0 0x001550B0 */
#include "ps2types.h"
#include "game/camera.h"

extern u8 *g_camera; /* D_001F1AA0 */

/**
 * camera_update_view_matrix - recompute cam->view_matrix (+0x40) = base_view (+0x180) * model_matrix (+0x3C0).
 *
 * Defaults `cam` to g_camera when NULL.
 * 2 callers (func_00168580, func_0016A910).
 * @orig func_001550B0
 */
void camera_update_view_matrix(u8 *cam)
{
    if (cam == NULL) {
        cam = g_camera;
    }
    if ((cam + 0x3C0) != NULL) {
        ps2_vmul_mat4x4((f32 *)(cam + 0x40), (const f32 *)(cam + 0x180), (const f32 *)(cam + 0x3C0));
    } else {
        const u32 *s = (const u32 *)(cam + 0x180);
        u32 *d = (u32 *)(cam + 0x40);
        s32 i;
        for (i = 0; i < 16; i++) d[i] = s[i];
    }
}
