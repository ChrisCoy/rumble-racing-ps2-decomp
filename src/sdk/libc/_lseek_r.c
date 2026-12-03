/* @orig func_00118878 0x00118878 */
#include "ps2types.h"

extern s32 D_0024AFE0;

extern s32 libc_getpid_stub(u32 arg0, u32 arg1, u32 arg2);

/**
 * func_00118878 - Clears global D_0024AFE0, calls func_001099F0 with (arg1, arg2, arg3),
 * and if the return value is -1 and D_0024AFE0 is non-zero, stores D_0024AFE0 into *outVal.
 * Returns the status returned by func_001099F0.
 */
s32 _lseek_r(s32 *outVal, u32 arg1, u32 arg2, u32 arg3) {
    s32 ret;
    s32 err;

    D_0024AFE0 = 0;
    ret = libc_getpid_stub(arg1, arg2, arg3);
    if (ret == -1) {
        err = D_0024AFE0;
        if (err != 0) {
            *outVal = err;
        }
    }
    return ret;
}
