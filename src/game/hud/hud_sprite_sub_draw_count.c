#include "ps2types.h"
#include "game/hud.h"

extern void hud_format_two_digits(char *out, s32 val, s32 pad_zero); /* func_001D6E90 */
extern void hud_draw_shadowed_text(f32 x, f32 y, f32 scale, char *str, s32 mode, s32 color_idx); /* func_001D67A0 */

/* Draws the 2-digit badge count (2..99) next to a HUD sprite sub-object. */
void hud_sprite_sub_draw_count(HudSpriteSub *sub)
{
    s32 count = sub->blink_cycles;
    if (count >= 2) {
        f32 radius = *(f32 *)((u8 *)sub + 0x62c);
        f32 scale = *(f32 *)((u8 *)sub + 0x63c);
        f32 base_x = *(f32 *)((u8 *)sub + 0x630);
        f32 base_y = *(f32 *)((u8 *)sub + 0x634);
        f32 pos_x = base_x + (1.4f * radius) * scale;
        f32 pos_y = base_y + (-0.8f * radius) * scale;
        char buf[4];

        if (count < 0) {
            count = 0;
        } else if (count >= 100) {
            count = 99;
        }
        hud_format_two_digits(buf, count, 0);
        buf[2] = '\0';
        hud_draw_shadowed_text(pos_x, pos_y, *(f32 *)((u8 *)sub + 0x63c) * 0.65f, buf, 1, 0);
    }
}
