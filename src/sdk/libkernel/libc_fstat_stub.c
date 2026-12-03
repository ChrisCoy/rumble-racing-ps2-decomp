/* @orig func_00109AB0 0x00109AB0 */
#include "ps2types.h"

s32 libc_fstat_stub(u32 unused, u8 *ctx)
{
    (void)unused;
    *(u64 *)(ctx + 0x48) = 0;
    *(u32 *)(ctx + 4) = 0x2000;
    return 0;
}
