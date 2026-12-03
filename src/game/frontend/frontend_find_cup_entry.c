/* @orig func_001A51F0 0x001A51F0 */
#include "ps2types.h"

typedef struct FrontendCupEntry {
    u8 count;
    s8 id;
    u8 _pad_02[6];
} FrontendCupEntry;

extern FrontendCupEntry D_001F2170[];
extern u8 *D_001F28FC;

/* Finds a cup/class entry matching target (or bitwise-inverted target in the 3-slot pair table), or -1. */
s32 frontend_find_cup_entry(s32 target) {
    if (target < 0) {
        s32 mapped = -1 - target;
        u8 *ptr = D_001F28FC;
        s32 i = 0;

        do {
            s8 idx1 = (s8)ptr[0xA0F];
            if (D_001F2170[idx1].id == mapped) {
                return i;
            }

            s8 idx2 = (s8)ptr[0xA10];
            if (D_001F2170[idx2].id == mapped) {
                return i;
            }

            i++;
            ptr += 3;
        } while (i < 3);
    } else {
        s32 count = D_001F2170[0].count;
        s32 i;

        for (i = 0; i < count; i++) {
            if (D_001F2170[i].id == target) {
                return i;
            }
        }
    }

    return -1;
}
