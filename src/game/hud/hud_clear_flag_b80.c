#include "ps2types.h"

/* Clears the byte flag at offset +0xB80 of a player HUD slot. */
void hud_clear_flag_b80(u8 *hud)
{
    *(u8 *)(hud + 0xb80) = 0;
}
