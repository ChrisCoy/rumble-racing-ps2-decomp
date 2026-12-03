/* @orig func_001D1BC0 0x001D1BC0 */
#include "ps2types.h"

extern s32 hud_get_player_mode(void *player_hud);
extern void hud_format_ratio_digits(void *out, u32 total, u32 cur);
extern void hud_draw_shadowed_text(f32 x, f32 y, f32 scale, const char *text, u8 font, u32 color_idx);

extern u32 D_001EDB40[]; /* visibility flags ($gp-0x3BB0) */
extern u8  D_001EDBC8[]; /* per-mode lap counter layout ($gp-0x3B28) */

/* Draws the player's "cur/total" lap counter when visibility bit 0x10 is set and mode < 3. */
void hud_draw_lap_counter(u8 *player_hud)
{
    u8 text[8];
    u32 row;
    f32 x, y, scale;
    f32 *layout;

    if ((D_001EDB40[player_hud[0xC47]] & 0x10) != 0) {
        if ((hud_get_player_mode(player_hud) & 0xFF) < 3) {
            hud_format_ratio_digits(text, *(u32 *)(player_hud + 0xC64), *(u32 *)(player_hud + 0xC68));
            row = (u32)player_hud[0xC46] << 8;
            layout = (f32 *)&D_001EDBC8[row];
            x = layout[0];
            y = layout[1];
            scale = layout[2];
            hud_draw_shadowed_text(x, y, scale, (const char *)text, 3, 0);
        }
    }
}
