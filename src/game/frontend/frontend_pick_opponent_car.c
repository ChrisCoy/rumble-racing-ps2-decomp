/* @orig func_00187560 0x00187560 */
#include "ps2types.h"

/*
 * func_00187560
 *
 * Clamps input difficulty/level parameter to [1, 6], then loops picking / verifying
 * entries against global tables until an entry matches or conditions are met.
 */

extern s32 math_rand_next_a(void); /* func_00127ED0 */

extern u8 D_001F2904;
extern s32 D_001F2908;
extern u16 D_001F290C;
extern volatile u8 D_002288B2;

/*
 * Struct at D_001EAC80: element size is 28 bytes (0x1c = 14 * 2 = 7 * 4)
 * Offset 4 within the struct is an unsigned 16-bit field.
 */
struct Entry_1EAC80 {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    u8 pad[22];
};

extern struct Entry_1EAC80 D_001EAC80[];
extern s16 D_001EBBE0[][3];

s32 frontend_pick_opponent_car(s32 level, s32 excludeIdx) {
    s32 i;
    s32 randVal;
    s32 modVal;

    if (level < 1) {
        level = 1;
    } else if (level > 6) {
        level = 6;
    }

    while (1) {
        D_001F290C++;
        for (i = D_001F2908 - 1; i >= 0; i--) {
            s16 entryIdx = D_001EBBE0[D_002288B2][i];
            if (level == D_001EAC80[entryIdx].unk4) {
                D_001F2904 = 1;
                D_001F2908--;
                return entryIdx;
            }
        }

        randVal = math_rand_next_a();
        modVal = ((s32)D_001F290C + randVal) % 36;
        if (modVal < 0) {
            modVal = -modVal;
        }

        if (level == D_001EAC80[modVal].unk4 && modVal != excludeIdx) {
            return modVal;
        }
    }
}
