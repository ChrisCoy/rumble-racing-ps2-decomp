/* @orig func_00107698 0x00107698 */
#include "ps2types.h"

/* Dispatches an MPEG callback selected by *a1 from the table at *(a0 + 0x40). */
u64 _dispatchMpegCallback(void *a0, s32 *a1) {
    u64 result = 0;

    if (a0 != 0) {
        u32 table = *(u32 *)((u8 *)a0 + 0x40);

        if (table != 0) {
            u32 entry = table + ((u32)*a1 << 3);
            u32 callback = *(u32 *)(entry + 0x0c);

            if (callback != 0) {
                u32 arg = *(u32 *)(entry + 0x10);
                result = ((u64 (*)(void *, s32 *, u32))callback)(a0, a1, arg);
            }
        }
    }

    return result;
}
