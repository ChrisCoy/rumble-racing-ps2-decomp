/* @orig func_00107F20 0x00107F20 */
#include "ps2types.h"

/* Forward declarations */
extern void _dispatchMpegCallback(void *p0, void *p1);
extern void mpeg_print_error(const char *msg);

extern void *D_001DB5E4;

/**
 * func_00107F20 (_Error)
 *
 * Checks if a logging/error subsystem structure is initialized:
 *   D_001DB5E4 != NULL && D_001DB5E4->field_0x40 != NULL && D_001DB5E4->field_0x40->field_0xC != NULL
 * If all exist, it prepares a 2-element array/struct on the stack containing
 * { 0, msg } and invokes func_00107698(&D_001DB5E4, stack_struct).
 * Otherwise, falls back to func_00107EE0(msg).
 */
void _Error(const char *msg) {
    u32 stack_args[2];
    u8 *ptr = (u8 *)D_001DB5E4;

    if (ptr != NULL) {
        u8 *sub1 = *(u8 **)(ptr + 0x40);
        if (sub1 != NULL) {
            u8 *sub2 = *(u8 **)(sub1 + 0x0C);
            if (sub2 != NULL) {
                stack_args[1] = (u32)msg;
                stack_args[0] = 0;
                _dispatchMpegCallback(ptr, stack_args);
                return;
            }
        }
    }

    mpeg_print_error(msg);
}
