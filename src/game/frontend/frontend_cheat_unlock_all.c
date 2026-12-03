/* @orig func_00186FC0 0x00186FC0 */
#include "ps2types.h"

extern u8 D_00228640[];
extern u8 D_00228723;

/**
 * Unlock-all cheat handler: marks all 36 cars (3 tiers each), 8x2 tracks,
 * and 13 cups as unlocked in the save profile D_00228640, and sets D_00228723 = 1.
 *
 * @orig func_00186FC0
 */
void frontend_cheat_unlock_all(void)
{
    s32 i;
    s32 j;

    for (i = 0; i < 36; i++) {
        D_00228640[0x102 + i * 3] = 1;
        D_00228640[0x103 + i * 3] = 1;
        D_00228640[0x104 + i * 3] = 1;
    }
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 2; j++) {
            D_00228640[0x16e + i * 2 + j] = 1;
        }
    }
    for (i = 0; i < 11; i += 2) {
        D_00228640[0x17e + (i / 2) * 28] = 1;
        D_00228640[0x18c + (i / 2) * 28] = 1;
    }
    while (i < 13) {
        D_00228640[0x17e + i * 14] = 1;
        i++;
    }
    D_00228723 = 1;
}
