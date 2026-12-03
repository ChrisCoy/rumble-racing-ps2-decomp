/* @orig func_001D5770 0x001D5770 */
#include "ps2types.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void hud_dial_set_inner_pos(u8 *dial, f32 x, f32 y); /* func_001D5750 */

/**
 * Stores the HUD dial position at +0x630/+0x634 and tail-calls hud_dial_set_inner_pos.
 *
 * @orig func_001D5770
 */
void hud_dial_set_pos(u8 *dial, f32 x, f32 y)
{
    *(f32 *)(dial + 0x630) = x;
    *(f32 *)(dial + 0x634) = y;
    hud_dial_set_inner_pos(dial, x, y);
}
