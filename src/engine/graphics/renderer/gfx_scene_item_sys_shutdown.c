/* @orig func_00169700 0x00169700 */
#include "ps2types.h"

extern u8 *D_001f2450;
extern u8 *D_001e9ba0;

/**
 * Shuts down the scene render item (D_001f2450): invalidates its handle slot
 * (+0x7F0 = -1) and decrements the active render-item count at g_render_state+0x580.
 *
 * @orig func_00169700
 */
void gfx_scene_item_sys_shutdown(void)
{
    *(s32 *)(D_001f2450 + 0x7f0) = -1;
    *(s32 *)(D_001e9ba0 + 0x580) -= 1;
}
