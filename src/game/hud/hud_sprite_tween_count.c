#include "ps2types.h"
#include "game/hud.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern s32 hud_tween_ring_count(u8 *ring); /* func_001D4430 */

/* Returns the number of queued tweens on a HUD sprite node (ring at +0x60). */
s32 hud_sprite_tween_count(u8 *sprite_node)
{
    return hud_tween_ring_count(sprite_node + HUD_SPRITE_TWEEN_OFFSET);
}
