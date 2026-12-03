#include "ps2types.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void hud_score_add(void *player_hud, s32 delta); /* func_001D0B70 */
extern u8 *g_hud_mgr;

/* Adds `delta` to player `player`'s HUD score via func_001D0B70. */
void hud_add_score(s32 player, s32 delta)
{
    s32 scaled = (player << 4) - player;
    s32 offset = ((scaled << 3) - scaled) << 5; /* player * 0xD20 */
    hud_score_add(g_hud_mgr + offset + 0x640, delta);
}
