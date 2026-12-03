#include "ps2types.h"
#include "game/camera.h"

extern Camera *g_camera;

/* Returns the signed depth of `point` along `cam`'s forward axis (uses g_camera if NULL). */
f32 camera_depth_of_point(Camera *cam, const f32 *point)
{
    const f32 *eye;
    const f32 *fwd;
    f32 d0, d1, d2;

    if (cam == NULL) {
        cam = g_camera;
    }

    eye = (const f32 *)((u8 *)cam + __builtin_offsetof(Camera, world_mat) + 0x30);
    fwd = (const f32 *)((u8 *)cam + __builtin_offsetof(Camera, world_mat) + 0x20);
    d0 = (point[0] - eye[0]) * fwd[0];
    d1 = (point[1] - eye[1]) * fwd[1];
    d2 = (point[2] - eye[2]) * fwd[2];
    return d2 + (d0 + d1);
}
