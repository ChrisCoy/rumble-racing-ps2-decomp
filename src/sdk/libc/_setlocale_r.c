/* @orig func_00118788 0x00118788 */
#include "ps2types.h"

/*
 * Re-entrant setlocale (_setlocale_r).
 * Checks the locale string against "C" (0x001e7240) and "" (0x001e7230) using strcmp (func_0011AE00).
 * If valid, updates locale fields in the re-entrancy struct and returns the default "C" locale string.
 * Returns NULL (0) if the locale is unrecognized.
 */

extern s32 strcmp(const char *str1, const char *str2);
extern char D_001E7240[];
extern char D_001E7230[];

char *_setlocale_r(void *reent, s32 category, const char *locale) {
    if (locale != NULL) {
        if (strcmp(locale, D_001E7240) != 0 && strcmp(locale, D_001E7230) != 0) {
            return NULL;
        }
        *(const char **)((u8 *)reent + 0x34) = locale;
        *(s32 *)((u8 *)reent + 0x30) = category;
    }
    return D_001E7240;
}
