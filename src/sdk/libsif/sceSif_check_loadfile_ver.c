/* @orig func_0010DAA0 0x0010DAA0 */
#include "ps2types.h"

/*
 * Checks two conditions using func_0011954C:
 * 1. Checks buffer/object at 0x001F9FA8 against 0x001DBF5C with size/flag 4.
 * 2. If non-zero, checks 0x001F9FA8 against the pointer loaded from D_001DBF8C with size/flag 4.
 * Returns true (1) if both succeed, false (0) otherwise.
 */

extern s32 memcmp(void *arg0, void *arg1, s32 arg2);

extern u8 D_001F9FA8[];
extern u8 D_001DBF5C[];
extern void *D_001DBF8C;

s32 sceSif_check_loadfile_ver(void) {
    s32 result = 0;

    if (memcmp(D_001F9FA8, D_001DBF5C, 4) != 0) {
        if (memcmp(D_001F9FA8, D_001DBF8C, 4) != 0) {
            result = 1;
        }
    }

    return result;
}
