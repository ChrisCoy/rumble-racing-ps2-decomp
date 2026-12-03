/* @orig func_00116678 0x00116678 */
#include "ps2types.h"

/* Global errno / error variable at 0x0024AFE0:
 * lui $s0, 0x25 (0x00250000) - 0x5020 = 0x0024AFE0
 */
extern s32 D_0024AFE0;

/* func_001099E0 called with $a0 = param_2 (fd) */
extern s32 _close_stub(void); /* stub (returns -1); original passes fd in $a0 but callee ignores it */

/*
 * func_00116678 (_close_r)
 *
 * Closes a file descriptor via func_001099E0. If the call fails with -1
 * and an errno was set in D_0024AFE0, writes the error code into *err_ptr.
 * Returns the result of func_001099E0.
 */
s32 _close_r(s32 *err_ptr, s32 fd) {
    s32 ret;
    s32 err;

    D_0024AFE0 = 0;
    ret = _close_stub();
    if (ret == -1) {
        err = D_0024AFE0;
        if (err != 0) {
            *err_ptr = err;
        }
    }
    return ret;
}
