/* @orig func_001D25D0 0x001D25D0 */
#include "ps2types.h"

extern void hud_clear_flag_b80(u8 *player_hud);

/* Resets a player HUD slot's banner flag (+0xB80) and clears its three banner fields (+0xBA0..+0xBA8). */
void hud_player_reset_banner(u8 *player_hud) {
    hud_clear_flag_b80(player_hud);
    *(u32 *)(player_hud + 0xBA0) = 0;
    *(u32 *)(player_hud + 0xBA4) = 0;
    *(u32 *)(player_hud + 0xBA8) = 0;
}
