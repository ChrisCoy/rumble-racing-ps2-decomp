/* @orig func_0010A708 0x0010A708 */
#include "ps2types.h"

void QueuePeekReadDone(u8 *q)
{
    u32 cap = *(u32 *)q;
    u32 tail = *(u32 *)(q + 8) + 1;
    *(s32 *)(q + 4) -= 1;
    if (tail == (u32)q + cap + 0x10u) {
        tail = (u32)q + 0x10u;
    }
    *(u32 *)(q + 8) = tail;
}
