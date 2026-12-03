#include "ps2types.h"

extern void hud_powerup_slots_clear_all(u8 player_idx); /* func_001D4160 */

/*
 * car_powerup_reset_all (@orig func_0017F310)
 *
 * Clears all held powerup slots (+0x124..0x135) and transient active effects
 * (types 1, 6, 8, 10 at +0x138) for a car, and clears its HUD powerup trays
 * if it is a human player (car[0xC6] == 1).
 */
void car_powerup_reset_all(u8 *car)
{
    s32 i;

    if (car[0xc6] == 1) {
        u8 *player_info = *(u8 **)(car + 0x158);
        hud_powerup_slots_clear_all(*player_info);
    }

    for (i = 0; i < 2; i++) {
        *(u32 *)(car + 0x124 + i * 4) = 0;
        *(u32 *)(car + 0x12c + i * 4) = 0;
        *(s8 *)(car + 0x134 + i) = -1;
    }

    for (i = 0; i < 4; i++) {
        s8 type = *(s8 *)(car + 0x138 + i * 8);
        if (type == 10 || type == 8 || type == 6 || type == 1) {
            *(u32 *)(car + 0x13c + i * 8) = 0;
        }
    }
}
