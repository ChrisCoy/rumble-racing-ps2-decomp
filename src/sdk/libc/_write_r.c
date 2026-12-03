/* @orig func_0011CC70 0x0011CC70 */
#include "ps2types.h"

/* Global variable at 0x0024AFE0 (0x00250000 - 0x5020) */
extern s32 D_0024AFE0;

/* Callee declaration */
extern s32 write(s32 arg0, s32 arg1, s32 arg2);

/*
 * func_0011CC70
 *
 * Calls func_001098C0 with (arg1, arg2, arg3) after zeroing D_0024AFE0.
 * If the callee returns -1 and D_0024AFE0 was modified to non-zero,
 * saves D_0024AFE0 into *outVal. Returns the result of func_001098C0.
 */
s32 _write_r(s32 *outVal, s32 arg1, s32 arg2, s32 arg3) {
    s32 result;
    s32 err;

    D_0024AFE0 = 0;
    result = write(arg1, arg2, arg3);

    if (result == -1) {
        err = D_0024AFE0;
        if (err != 0) {
            *outVal = err;
        }
    }

    return result;
}
