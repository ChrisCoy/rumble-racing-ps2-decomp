#include "ps2types.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern u8 *g_hud_mgr;
extern void hud_update_gear_icon(void *player_hud); /* func_001D25A0 */

/* Updates speed/RPM fields (+0x12B8..+0x12C4) on player `player`'s HUD slot and tail-calls func_001D25A0. */
void hud_set_speed_and_rpm(s32 player, u32 val1, u32 val2, u32 val3, f32 fval)
{
    u8 *entry = g_hud_mgr + player * 0xD20;
    *(u32 *)(entry + 0x12B8) = val1;
    *(u32 *)(entry + 0x12C0) = val2;
    *(u32 *)(entry + 0x12C4) = val3;
    *(f32 *)(entry + 0x12BC) = fval;
    hud_update_gear_icon(entry + 0x640);
}
