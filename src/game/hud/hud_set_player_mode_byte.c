/* @orig func_001D3F10 0x001D3F10 */
#include "ps2types.h"

extern u8 *D_FFFFD7E0; /* g_hud_mgr ($gp-0x2820) */

/* Sets the HUD layout mode byte (+0x640 + 0xC46 = +0x1286) for player `player_idx`. */
void hud_set_player_mode_byte(s32 player_idx, u8 mode)
{
    s32 offset = (player_idx << 4) - player_idx;
    offset = ((offset << 3) - offset) << 5;
    D_FFFFD7E0[offset + 0x1286] = mode;
}
