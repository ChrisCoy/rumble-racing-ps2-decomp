/* @orig func_00117AB8 0x00117AB8 */
#include "ps2types.h"

extern u8 *_impure_ptr;

u8 *libc_get_reent(void)
{
    return _impure_ptr;
}
