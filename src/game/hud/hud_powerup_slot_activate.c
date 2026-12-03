#include "ps2types.h"

extern u8 *g_hud_mgr;
extern void hud_powerup_b_anim_activate(u8 *player_hud, u32 val, s32 slot); /* func_001D2F50 */
extern void hud_powerup_b_remove_and_shift(u8 *player_hud, s32 slot); /* func_001D2BF0 */

/* Activates powerup HUD slot `slot` on `player`'s HUD (g_hud_mgr + player*0xD20 + 0x640). */
void hud_powerup_slot_activate(s32 player, s32 slot)
{
    u8 *base = g_hud_mgr + player * 0xD20 + 0x640;
    u32 val = *(u32 *)(base + slot * 12 + 0xBC4);
    hud_powerup_b_anim_activate(base, val, slot);
    hud_powerup_b_remove_and_shift(base, slot);
}
