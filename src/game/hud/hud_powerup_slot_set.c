#include "ps2types.h"

extern u8 *g_hud_mgr;
extern void hud_widget_stop_blink(void *widget);             /* func_001D01B0 */
extern void hud_powerup_a_anim_exit(void *player_hud, u32 sprite, u32 slot); /* func_001D2E70 */
extern void hud_powerup_a_replace(void *player_hud, u32 slot, u32 item_id); /* func_001D3A50 */

/* Replaces powerup HUD slot `slot` on `player`'s HUD with `item_id`. */
void hud_powerup_slot_set(s32 player, u32 slot, u32 item_id)
{
    u8 *base;
    u8 *widget;

    base = g_hud_mgr + (player * 0xD20) + 0x640;
    widget = base + ((s32)slot * 8) + 0xBB0;

    hud_widget_stop_blink(widget);
    hud_powerup_a_anim_exit(base, *(u32 *)(widget + 4), slot);
    hud_powerup_a_replace(base, slot, item_id);
}
