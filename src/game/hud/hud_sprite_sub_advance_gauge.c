#include "ps2types.h"

extern void hud_sprite_sub_add_count(u8 *sprite, s32 delta);             /* func_001D4580 */
extern void hud_sprite_sub_set_badge(u8 *sprite, f32 ratio, u32 index);  /* func_001D4590 */

/*
 * hud_sprite_sub_advance_gauge (@orig func_001D7540)
 *
 * Advances a HUD powerup gauge sprite by `delta` steps. Whole-number deltas
 * forward directly to hud_sprite_sub_add_count; fractional deltas wrap across
 * step duration (+0x614) and update the badge ratio and index.
 */
void hud_sprite_sub_advance_gauge(u8 *sprite, f32 delta)
{
    s32 whole = (s32)delta;
    if (delta == (f32)whole) {
        hud_sprite_sub_add_count(sprite, whole);
    } else {
        f32 step = *(f32 *)(sprite + 0x614);
        f32 remaining = (*(f32 *)(sprite + 0x620) - *(f32 *)(sprite + 0x61c))
                      + step * (1.0f - *(f32 *)(sprite + 0x618))
                      - delta * step;
        s32 extra = 0;
        if (remaining < 0.0f) {
            f32 neg_rem = -remaining;
            s32 wraps = (s32)(neg_rem / step);
            extra = wraps + 1;
            remaining = step - (neg_rem - (f32)wraps * step);
        }
        hud_sprite_sub_set_badge(sprite, 1.0f - (remaining / *(f32 *)(sprite + 0x614)), (u32)(*(s32 *)(sprite + 0x628) + extra));
    }
}
