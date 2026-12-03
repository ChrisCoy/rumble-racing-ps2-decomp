/* @orig func_00155760 0x00155760 */
#include "ps2types.h"
#include "game/camera.h"

extern Camera *g_camera; /* D_001F1AA0 */
extern void camera_rebuild(Camera *cam); /* func_00154750 */

/**
 * camera_set_screen - set screen dimensions and aspect ratios (+0x488..+0x4A8) and optionally rebuild.
 *
 * Defaults `cam` to g_camera when NULL.
 * 2 callers (camera_init, func_001B44B0).
 * @orig func_00155760
 */
void camera_set_screen(Camera *cam, s32 rebuild, f32 width, f32 height, f32 aspect_w, f32 aspect_h) {
    if (cam == NULL) {
        cam = g_camera;
    }

    cam->screen_w = width;
    cam->screen_h = height;
    cam->screen_half_w = width * 0.5f;
    cam->screen_half_h = height * 0.5f;
    cam->aspect_w = aspect_w;
    cam->aspect_h = aspect_h;
    cam->aspect_ratio = aspect_w / aspect_h;
    cam->inv_aspect_ratio = aspect_h / aspect_w;
    cam->screen_aspect = width / height;

    if (rebuild != 0) {
        camera_rebuild(cam);
    }
}
