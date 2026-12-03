/* @orig func_00155700 0x00155700 */
#include "ps2types.h"
#include "game/camera.h"

extern Camera *g_camera; /* D_001F1AA0 */
extern void camera_rebuild(Camera *cam); /* func_00154750 */

/**
 * camera_set_pixel_aspect - set pixel aspect scales (+0x478/+0x47C) and reciprocals (+0x480/+0x484).
 *
 * Default values from camera_init are (1.0f, 7/6 = 1.1666666f). Defaults `cam` to g_camera when NULL.
 * 2 callers (camera_init, ...).
 * @orig func_00155700
 */
void camera_set_pixel_aspect(Camera *cam, s32 rebuild, f32 sx, f32 sy) {
    if (cam == NULL) {
        cam = g_camera;
    }

    cam->pixel_aspect_x = sx;
    cam->pixel_aspect_y = sy;
    cam->inv_pixel_aspect_x = 1.0f / sx;
    cam->inv_pixel_aspect_y = 1.0f / sy;

    if (rebuild != 0) {
        camera_rebuild(cam);
    }
}
