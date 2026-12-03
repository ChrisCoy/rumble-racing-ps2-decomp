/* @orig func_001D27D0 0x001D27D0 */
#include "ps2types.h"

/* Resets a player HUD slot's powerup tray-B entry count (+0xC40) to 0. */
void hud_powerup_b_reset_count(u8 *player_hud)
{
    *(u32 *)(player_hud + 0xc40) = 0;
}
