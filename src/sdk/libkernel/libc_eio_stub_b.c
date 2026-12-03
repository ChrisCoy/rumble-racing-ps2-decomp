/* @orig func_00109AF8 0x00109AF8 */
#include "ps2types.h"

extern s32 *libc_get_reent(void);

/* Calls func_00117AB8, writes 5 to the returned pointer, and returns -1. */
s32 libc_eio_stub_b(void) {
    s32 *out = libc_get_reent();
    *out = 5;
    return -1;
}
