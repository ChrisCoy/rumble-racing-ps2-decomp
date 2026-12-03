/* @orig func_00155500 0x00155500 */
#include "ps2types.h"
#include "game/camera.h"

extern Camera *g_camera; /* D_001F1AA0 */
extern f32 tanf(f32 x); /* func_001160A8 */
extern void camera_rebuild(Camera *cam); /* func_00154750 */

/**
 * camera_set_fov - set vertical FOV (radians), compute tan(fov/2) and 1/tan(fov/2), and optionally rebuild.
 *
 * Defaults `cam` to g_camera when NULL.
 * 6 callers.
 * @orig func_00155500
 */
void camera_set_fov(Camera *cam, s32 rebuild, f32 fov_rad) {
    if (cam == NULL) {
        cam = g_camera;
    }
    cam->fov = fov_rad;
    cam->tan_half_fov = tanf(fov_rad * 0.5f);
    cam->inv_tan_half_fov = 1.0f / cam->tan_half_fov;
    if (rebuild != 0) {
        camera_rebuild(cam);
    }
}
