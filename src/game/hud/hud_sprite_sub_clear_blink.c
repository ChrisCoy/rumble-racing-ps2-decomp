#include "ps2types.h"
#include "game/hud.h"

/* Clears the blink active/flag bytes on a HUD sprite sub-object. */
void hud_sprite_sub_clear_blink(HudSpriteSub *sub)
{
    sub->blink_active = 0;
    sub->blink_flag = 0;
}
