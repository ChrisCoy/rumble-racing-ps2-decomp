#include "ps2types.h"

/* @orig func_001D6790 0x001D6790 */
/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void hud_dial_set_color_range(void *sub, const void *src1, const void *src2); /* func_001D4BA0 */

/* Tail-calls func_001D4BA0 to set bounds/geometry on a HUD sprite sub-object. */
void hud_sprite_sub_set_bounds(void *sub, const void *src1, const void *src2)
{
    hud_dial_set_color_range(sub, src1, src2);
}
