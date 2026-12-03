#include "ps2types.h"
#include "game/hud.h"

/* Sets blink_active = 4 and clears blink_flag on a HUD sprite sub-object. */
void hud_sprite_sub_stop_blink(volatile u8 *sub)
{
    sub[__builtin_offsetof(HudSpriteSub, blink_active)] = 4;
    sub[__builtin_offsetof(HudSpriteSub, blink_flag)] = 0;
}
