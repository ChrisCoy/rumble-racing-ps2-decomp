/* @orig func_001D1800 0x001D1800 */
#include "ps2types.h"

extern void hud_tach_draw_rpm_arc(void *player_hud, f32 x, f32 y, f32 dt);
extern void hud_tach_draw_needle(f32 x, f32 y, void *player_hud);
extern void hud_tach_draw_bg(void *player_hud, f32 x, f32 y);
extern void hud_tach_draw_speed_digits(void *player_hud, f32 x, f32 y);

/* Draws the tachometer/speedometer gauge group when state visibility bit 0x2 is enabled. */
void hud_draw_tachometer_group(void *player_hud, f32 dt)
{
    u8 state_idx = *(u8 *)((u8 *)player_hud + 0xC47);
    extern u32 D_001EDB40[]; /* visibility flag table ($gp-0x3BB0) */

    if ((D_001EDB40[state_idx] & 2) != 0) {
        hud_tach_draw_rpm_arc(player_hud, 0.0f, 0.0f, dt);
        hud_tach_draw_needle(0.0f, 0.0f, player_hud);
        hud_tach_draw_bg(player_hud, 0.0f, 0.0f);
        hud_tach_draw_speed_digits(player_hud, 0.0f, 0.0f);
    }
}
