#include "ps2types.h"

/*
 * cam_rig_set_camera (@orig func_00157BA0)
 *
 * Binds a camera pointer into slot 0x00 of a camera rig.
 */
void cam_rig_set_camera(u8 *rig, u32 camera_ptr)
{
    *(u32 *)(rig + 0x0) = camera_ptr;
}
