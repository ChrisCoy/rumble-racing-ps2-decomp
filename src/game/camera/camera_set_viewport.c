/* @orig func_001555F0 0x001555F0 */
#include "ps2types.h"
#include "game/camera.h"

extern Camera *g_camera; /* D_001F1AA0 */
extern void camera_rebuild(Camera *cam); /* func_00154750 */

/**
 * camera_set_viewport - set camera viewport (x, y, w, h), compute scaled/centered rect, and optionally rebuild.
 *
 * Defaults `cam` to g_camera when NULL.
 * 5 callers.
 * @orig func_001555F0
 */
void camera_set_viewport(Camera *cam, s32 rebuild, f32 x, f32 y, f32 w, f32 h) {
    Camera *p = cam;
    f32 half_w;
    f32 half_h;
    f32 aspect;
    f32 gs_center = 2048.0f;

    if (p == NULL) {
        p = g_camera;
    }

    p->vp_w = w;
    half_w = w * 0.5f;
    p->vp_h = h;
    p->vp_half_w = half_w;
    half_h = h * 0.5f;
    p->vp_half_h = half_h;

    p->_unk_430 = p->vp_w * p->aspect_w;
    p->_unk_434 = p->vp_h * p->aspect_h;
    p->_unk_450 = p->vp_half_w * p->aspect_w;
    p->_unk_454 = p->vp_half_h * p->aspect_h;

    p->vp_x = x;
    p->vp_y = y;
    p->_unk_440 = x * p->aspect_w;
    p->_unk_444 = y * p->aspect_h;

    aspect = p->vp_w / p->vp_h;
    cam->vp_aspect = aspect;
    cam->_unk_45C = aspect * cam->aspect_ratio;

    p->_unk_420 = p->_unk_440 + ((gs_center - p->screen_half_w) + p->_unk_450);
    p->_unk_424 = p->_unk_444 + ((gs_center - p->screen_half_h) + p->_unk_454);

    if (rebuild != 0) {
        camera_rebuild(p);
    }
}
