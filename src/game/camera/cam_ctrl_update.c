#include "ps2types.h"
#include "game/camera.h"

extern void camera_rebuild(void *cam); /* func_00154750 */

/*
 * Updates a camera controller: latches cam->ground_y (+0x5D0) if valid (!= -16384.0f),
 * invokes the controller's virtual update callback (+0x20), and rebuilds camera matrices.
 */
void cam_ctrl_update(f32 dt, void *ctrl, s32 slot)
{
    void **p = (void **)ctrl;
    Camera *cam = (Camera *)p[0];
    f32 ground_y = cam->ground_y;

    if (ground_y != -16384.0f) {
        *(f32 *)((u8 *)ctrl + 4) = ground_y;
    }

    ((void (*)(f32, void *, s32))p[8])(dt, ctrl, slot);
    camera_rebuild(p[0]);
}
