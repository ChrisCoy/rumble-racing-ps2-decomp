/* @orig func_0010DB08 0x0010DB08 */
#include "ps2types.h"

/*
 * func_0010DB08 (sceSifLoadFileReset)
 *
 * Resets the SIF load file system state by clearing a status flag (-1)
 * and invoking func_00119794 (sceSifSendCmd / RPC reset) with a buffer
 * descriptor and size 4, returning 0.
 */

extern s32 D_001DBF88;
extern u8 D_001F9FA8[];
extern s32 memset(void *addr, s32 arg1, s32 size);

s32 sceSifLoadFileReset(void) {
    D_001DBF88 = -1;
    memset(D_001F9FA8, 0, 4);
    return 0;
}
