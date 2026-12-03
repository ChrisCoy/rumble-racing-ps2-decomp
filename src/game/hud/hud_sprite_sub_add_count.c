#include "ps2types.h"
#include "game/hud.h"

/* Adds `delta` to the badge/stack counter (+0x628) of a HUD sprite sub-object. */
void hud_sprite_sub_add_count(HudSpriteSub *sub, s32 delta)
{
    sub->blink_cycles += delta;
}
