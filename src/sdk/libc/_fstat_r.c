/* @orig func_001182B8 0x001182B8 */
#include "ps2types.h"

/*
 * Address: 0x001182B8
 * Calls func_00109AB0(arg1, arg2) after zeroing global D_0024AFE0 in the call delay slot.
 * If func_00109AB0 returns -1 and D_0024AFE0 is non-zero, writes D_0024AFE0 to *outVal.
 * Returns the result of func_00109AB0.
 */

extern s32 D_0024AFE0;
extern s32 libc_fstat_stub(s32 arg0, s32 arg1);

s32 _fstat_r(s32 *outVal, s32 arg1, s32 arg2) {
    s32 res;
    s32 err;

    D_0024AFE0 = 0;
    res = libc_fstat_stub(arg1, arg2);

    if (res == -1) {
        err = D_0024AFE0;
        if (err != 0) {
            *outVal = err;
        }
    }

    return res;
}
