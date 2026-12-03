/* @orig func_0011AC20 0x0011AC20 */
#include "ps2types.h"

extern u8 D_001E7099[];

/*
 * Case-insensitive string comparison (strcasecmp).
 * Compares two strings using a character attribute table at D_001E7099
 * where bit 0 indicates uppercase letters (which are converted to lowercase by +0x20).
 */
s32 strcasecmp(const char *str1, const char *str2)
{
    s32 c1;
    s32 c2;

    while (*str1 != '\0') {
        c1 = (s8)*str1;
        c2 = (s8)*str2;

        if (D_001E7099[c1] & 1) {
            c1 += 0x20;
        }
        if (D_001E7099[c2] & 1) {
            c2 += 0x20;
        }

        if (c1 != c2) {
            break;
        }

        str1++;
        str2++;
    }

    c1 = (u8)*str1;
    c2 = (u8)*str2;

    if (D_001E7099[c1] & 1) {
        c1 += 0x20;
    }
    if (D_001E7099[c2] & 1) {
        c2 += 0x20;
    }

    return c1 - c2;
}
