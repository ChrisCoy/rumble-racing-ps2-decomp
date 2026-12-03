/* @orig func_00154A30 0x00154A30 */
#include "ps2types.h"
#include "game/camera.h"

extern Camera *D_000003b0; /* $gp + 0x3b0 (gp-relative twin of g_camera) */
extern void math_euler_to_matrix(f32 rx, f32 ry, f32 rz, void *mtx); /* func_00121780 */
extern void camera_rebuild(Camera *cam); /* func_00154750 */

/**
 * camera_set_rotation - set camera orientation from Euler angles (rx, ry, rz) and optionally rebuild.
 *
 * Defaults `cam` to g_camera ($gp+0x3B0) when NULL.
 * 4 callers (func_001670A0, func_001B5CD0, func_001C6A90, func_001C71D0).
 * @orig func_00154A30
 */
void camera_set_rotation(f32 rx, f32 ry, f32 rz, Camera *cam, s32 rebuild)
{
    if (cam == NULL) {
        cam = D_000003b0;
    }
    math_euler_to_matrix(rx, ry, rz, &cam->world_mat);
    if (rebuild != 0) {
        camera_rebuild(cam);
    }
}
