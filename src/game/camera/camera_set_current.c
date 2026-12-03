/* @orig func_00154A20 0x00154A20 */
#include "ps2types.h"

extern u32 g_camera; /* D_001F1AA0 */

/**
 * camera_set_current - replace the active global camera (g_camera) and return the previous one.
 *
 * 3 callers (func_00134890, func_00166480, func_001C76E0).
 * @orig func_00154A20
 */
u32 camera_set_current(u32 new_cam)
{
    u32 old = g_camera;
    g_camera = new_cam;
    return old;
}
