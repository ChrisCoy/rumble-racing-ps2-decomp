#include "ps2types.h"
#include "game/hud.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void hud_dial_init(void *sub, f32 scale_z); /* func_001D4F10 */

/* Initializes a HUD sprite node's embedded sub-object (+0x11F0) with the pool's Z scale. */
void hud_sprite_node_init_sub(HudPool *pool, u8 *node)
{
    hud_dial_init(node + HUD_SPRITE_SUB_OFFSET, pool->scale_z);
}
