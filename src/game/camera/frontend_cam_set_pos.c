#include "ps2types.h"

extern void camera_rebuild(u8 *cam); /* func_00154750 */

/*
 * frontend_cam_set_pos (@orig func_001C5120)
 *
 * Copies a 128-bit position vector into camera+0x2F0 (defaulting to the
 * active camera at gp+0x3B0 when `cam == NULL`) and optionally rebuilds it.
 */
void frontend_cam_set_pos(u8 *cam, u128 *pos, s32 rebuild)
{
    if (cam == NULL) {
        cam = (u8 *)GP32(0x3B0);
    }
    *(u128 *)(cam + 0x2F0) = *pos;
    if (rebuild != 0) {
        camera_rebuild(cam);
    }
}
