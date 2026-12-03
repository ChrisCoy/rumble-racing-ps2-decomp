/* @orig func_001D27E0 0x001D27E0 */
#include "ps2types.h"

/* Resets a player HUD slot's powerup tray-A entry count (+0xC3C) to 0. */
void hud_powerup_a_reset_count(u8 *player_hud)
{
    *(u32 *)(player_hud + 0xc3c) = 0;
}
