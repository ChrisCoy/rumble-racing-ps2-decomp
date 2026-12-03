#include "ps2types.h"

extern u8 *g_hud_mgr;

/* Stores the byte field at +0x12C8 of player `player`'s HUD slot (stride 0xD20). */
void hud_set_gear_or_state(s32 player, u8 value)
{
    s32 scaled = (player << 4) - player;
    s32 offset = ((scaled << 3) - scaled) << 5; /* player * 0xD20 */
    *(g_hud_mgr + offset + 0x12C8) = value;
}
