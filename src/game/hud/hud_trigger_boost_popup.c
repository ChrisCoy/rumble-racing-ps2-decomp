#include "ps2types.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

typedef struct HudBoostSlot {
    u8  pad0[0xc58];
    f32 popup_value;
    u8  pad1[0xc4];
} HudBoostSlot;

typedef struct HudBoostMgr {
    u8           pad0[0x640];
    HudBoostSlot entries[1];
} HudBoostMgr;

extern HudBoostMgr *g_hud_mgr;
extern void hud_boost_popup_spawn(HudBoostSlot *slot); /* func_001D37E0 */

/* Sets the popup value (+0xC58) on player `player`'s HUD slot and triggers func_001D37E0. */
void hud_trigger_boost_popup(s32 player, f32 value)
{
    HudBoostSlot *slot = &g_hud_mgr->entries[player];
    slot->popup_value = value;
    hud_boost_popup_spawn(slot);
}
