#include "ps2types.h"

/* Returns the player HUD mode byte at offset +0xC46 of a player HUD slot. */
s32 hud_get_player_mode(u8 *hud)
{
    return (s32)*(s8 *)(hud + 0xc46);
}
