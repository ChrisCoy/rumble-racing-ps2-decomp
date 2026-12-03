/* @orig func_001D3EE0 0x001D3EE0 */
#include "ps2types.h"

extern u8 *D_ffffd7e0; /* g_hud_mgr ($gp-0x2820) */

/* Sets the u32 field at +0x12A8 in player `player_idx`'s 0xD20-byte HUD slot. */
void hud_set_field_12a8(s32 player_idx, u32 value) {
    s32 offset = (player_idx << 4) - player_idx;
    offset = ((offset << 3) - offset) << 5;
    *(u32 *)(D_ffffd7e0 + offset + 0x12A8) = value;
}
