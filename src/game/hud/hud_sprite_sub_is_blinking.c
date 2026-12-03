#include "ps2types.h"
#include "game/hud.h"

/* Returns non-zero if a HUD sprite sub-object's blink animation is active. */
s32 hud_sprite_sub_is_blinking(HudSpriteSub *sub)
{
    return (s32)sub->blink_active;
}
