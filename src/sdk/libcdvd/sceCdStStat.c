/* @orig func_00112488 0x00112488 */
#include "ps2types.h"

/* Extern declarations */
extern s32 D_001DBFE8;
extern char D_001E6AB8[];
extern void D_001DC040;

extern void printf(const char *str);
extern s32 sceCdStream(s32 a0, s32 a1, s32 a2, s32 a3, void *a4);

/*
 * sceCdStStat - checks debug logging flag and calls stream status handler
 */
s32 sceCdStStat(void)
{
    if (D_001DBFE8 > 0) {
        printf(D_001E6AB8);
    }
    return sceCdStream(0, 0, 0, 6, &D_001DC040);
}
