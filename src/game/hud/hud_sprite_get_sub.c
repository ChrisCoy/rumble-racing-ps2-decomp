#include "ps2types.h"
#include "game/hud.h"

/* Returns a pointer/address to the embedded HudSpriteSub (+0x11F0) of a HUD sprite node. */
u32 hud_sprite_get_sub(u32 sprite_node)
{
    return sprite_node + HUD_SPRITE_SUB_OFFSET;
}
