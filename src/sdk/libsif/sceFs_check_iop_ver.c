/* @orig func_0010CE90 0x0010CE90 */
#include "ps2types.h"

/*
 * Checks two conditions using func_0011954C on buffer D_001F9D38.
 * Returns true (1) if both calls return non-zero, otherwise 0.
 */

extern s32 memcmp(void *dst, void *src, s32 size);

extern u8 D_001F9D38[];
extern u8 D_001DBF5C[];
extern void *D_001DBF84;

s32 sceFs_check_iop_ver(void) {
    s32 result = 0;

    if (memcmp(D_001F9D38, D_001DBF5C, 4) != 0) {
        if (memcmp(D_001F9D38, D_001DBF84, 4) != 0) {
            result = 1;
        }
    }

    return result;
}
