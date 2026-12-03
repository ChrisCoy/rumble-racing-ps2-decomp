/* @orig func_001D3EB0 0x001D3EB0 */
#include "ps2types.h"

extern u8 *D_FFFFD7E0; /* g_hud_mgr ($gp-0x2820) */

/* Sets the u32 field at +0x12A4 in player `player_idx`'s 0xD20-byte HUD slot. */
void hud_set_field_12a4(s32 player_idx, u32 value)
{
    *(u32 *)(D_FFFFD7E0 + player_idx * 0xd20 + 0x12a4) = value;
}
