/* @orig func_001099B8 0x001099B8 */
#include "ps2types.h"

extern s32 *libc_get_reent(void);

/* Calls func_00117AB8 to obtain a pointer, sets its value to 5, and returns -1. */
s32 libc_eio_stub_a(void) {
    s32 *ptr = libc_get_reent();
    *ptr = 5;
    return -1;
}
