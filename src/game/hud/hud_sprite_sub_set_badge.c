#include "ps2types.h"
#include "game/hud.h"

/* Configures a HUD sprite sub-object in badge mode (blink_active = 3) with `phase` and `count`. */
void hud_sprite_sub_set_badge(HudSpriteSub *sub, f32 phase, u32 count)
{
    sub->blink_phase = phase;
    *(u32 *)&sub->blink_scale = 0;
    sub->blink_active = 3;
    sub->blink_timer = 0;
    sub->blink_cycles = (s32)count;
}
