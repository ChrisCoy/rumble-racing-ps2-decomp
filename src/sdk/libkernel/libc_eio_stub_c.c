/* @orig func_00109B20 0x00109B20 */
#include "ps2types.h"

extern s32 *libc_get_reent(void);

/* Sets the error status returned by func_00117AB8 to 5 (EIO) and returns -1. */
s32 libc_eio_stub_c(void) {
    s32 *err_ptr = libc_get_reent();
    *err_ptr = 5;
    return -1;
}
