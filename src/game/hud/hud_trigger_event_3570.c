#include "ps2types.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void hud_powerup_a_use(void *player_hud, s32 arg1); /* func_001D3570 */
extern u8 *g_hud_mgr;

/* Tail-calls func_001D3570 on player `player`'s HUD slot (+0x640). */
void hud_trigger_event_3570(s32 player, s32 arg1)
{
    hud_powerup_a_use(g_hud_mgr + player * 0xD20 + 0x640, arg1);
}
