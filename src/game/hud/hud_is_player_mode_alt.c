#include "ps2types.h"

extern s32 hud_get_player_mode(void *hud); /* func_001D01A0 */

/* Returns 1 if the player HUD mode (+0xC46) is >= 3, otherwise 0. */
s32 hud_is_player_mode_alt(void *hud)
{
    u8 mode = (u8)hud_get_player_mode(hud); /* $a0 passed through */
    return (mode < 3) ^ 1;
}
