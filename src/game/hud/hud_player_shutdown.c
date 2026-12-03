/* @orig func_001D28A0 0x001D28A0 */
#include "ps2types.h"
/* Tail-call thunk: keep frameless jump to match original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void hud_anim_mgr_free(u8 *anim_mgr);

/* Frees the HudAnimMgr embedded at offset 0xBF0 of a player HUD slot. */
void hud_player_shutdown(u8 *player_hud)
{
    hud_anim_mgr_free(player_hud + 0xbf0);
}
