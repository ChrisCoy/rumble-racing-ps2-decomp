#include "ps2types.h"

extern void hud_powerup_a_add(void *player_hud, u32 banner_id); /* func_001D38C0 */
extern void hud_powerup_b_add(f32 val, void *player_hud, u32 banner_id); /* func_001D36F0 */

extern u8  D_001E5068[]; /* HUD banner descriptor table (stride 0x80, kind at +0x08) */
extern u8 *g_hud_mgr;

/*
 * Displays HUD banner `banner_id` on player `player`'s HUD:
 * dispatches to func_001D38C0 (kinds 1..3) or func_001D36F0 (kind 0, with float `val`).
 */
void hud_show_banner(s32 player, u32 banner_id, f32 val)
{
    u8 kind;
    void *player_hud = (void *)(g_hud_mgr + (player * 0xD20) + 0x640);

    kind = D_001E5068[(u8)banner_id * 0x80];
    switch (kind) {
    case 3:
    case 2:
    case 1:
        hud_powerup_a_add(player_hud, banner_id);
        break;
    case 0:
        hud_powerup_b_add(val, player_hud, banner_id);
        break;
    default:
        break;
    }
}
