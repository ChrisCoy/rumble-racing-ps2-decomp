/* @orig func_00155170 0x00155170 */
#include "ps2types.h"
#include "game/camera.h"

extern u8 *g_camera; /* D_001F1AA0 */

/**
 * camera_update_mvp_matrix - recompute cam->mvp_matrix (+0x00) = base_mvp (+0x140) * model_matrix (+0x3C0).
 *
 * Defaults `cam` to g_camera when NULL.
 * 4 callers (func_00168580, func_0016A910, func_001B4680, func_001CDED0).
 * @orig func_00155170
 */
void camera_update_mvp_matrix(u8 *cam)
{
    if (cam == NULL) {
        cam = g_camera;
    }
    if ((cam + 0x3C0) != NULL) {
        ps2_vmul_mat4x4((f32 *)cam, (const f32 *)(cam + 0x140), (const f32 *)(cam + 0x3C0));
    } else {
        const u32 *s = (const u32 *)(cam + 0x140);
        u32 *d = (u32 *)cam;
        s32 i;
        for (i = 0; i < 16; i++) d[i] = s[i];
    }
}
