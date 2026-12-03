/* @orig func_001121A0 0x001121A0 */
#include "ps2types.h"

extern s32 D_001DC030;
extern s32 sceCdStream(s32 lsn, s32 arg1, s32 arg2, s32 arg3, s32 mode);

/*
 * func_001121A0 (sceCdStStart)
 * Starts CD stream read at given LSN with specified mode.
 * Sets stream active flag and calls internal stream start function.
 */
s32 sceCdStStart(s32 lsn, s32 mode) {
    D_001DC030 = 1;
    return sceCdStream(lsn, 0, 0, 1, mode);
}
