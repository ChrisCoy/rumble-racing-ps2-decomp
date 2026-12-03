#include "ps2types.h"

extern u8 *g_hud_mgr;

/* Stores the u32 field at +0x12B4 of player `player`'s HUD slot (stride 0xD20). */
void hud_set_lap_count(s32 player, u32 value)
{
    s32 offset = (player << 4) - player;
    offset = (offset << 3) - offset;
    offset <<= 5; /* player * 0xD20 */
    *(u32 *)(g_hud_mgr + offset + 0x12b4) = value;
}
