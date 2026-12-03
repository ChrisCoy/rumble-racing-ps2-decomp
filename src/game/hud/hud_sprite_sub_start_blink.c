#include "ps2types.h"
#include "game/hud.h"

/* Starts a blink/pulse animation on a HUD sprite sub-object. */
void hud_sprite_sub_start_blink(f32 rate, f32 cycles, f32 scale, HudSpriteSub *sub, u8 flag)
{
    s32 whole;
    f32 whole_f;

    sub->blink_rate = rate;
    sub->blink_scale = scale;
    sub->blink_flag = flag;
    sub->blink_timer = 0;
    sub->blink_active = 1;

    whole = (s32)cycles;
    whole_f = (f32)whole;
    if (cycles == whole_f) {
        sub->blink_phase = 1.0f;
        sub->blink_cycles = whole;
    } else {
        sub->blink_phase = cycles - whole_f;
        sub->blink_cycles = whole + 1;
    }
}
