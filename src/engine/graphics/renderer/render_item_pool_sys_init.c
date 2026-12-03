/* @orig func_0012D540 0x0012D540 */
#include "ps2types.h"

extern u32 *D_001E9AB8;

/**
 * Resets the render-item pool head/count at `*D_001E9AB8` to 0 during game_mode_init.
 *
 * @orig func_0012D540
 */
void render_item_pool_sys_init(void)
{
    *D_001E9AB8 = 0;
}
