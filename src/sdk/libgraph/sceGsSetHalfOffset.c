/* @orig func_00101900 0x00101900 */
#include "ps2types.h"

void sceGsSetHalfOffset(u8 *env, s16 x, s16 y, s16 flag)
{
    u64 v = *(u64 *)(env + 0x30);
    s32 w_bits = (s32)((v >> 16) & 0x7ffu);
    s32 h_bits = (s32)((v >> 48) & 0x7ffu);
    s64 dx = (s64)x - (s64)((u64)(s64)(w_bits + 1) >> 1);
    s64 dy = (s64)y - (s64)((u64)(s64)(h_bits + 1) >> 1);
    u64 lo = (u64)dx << 4;
    u64 hi;
    if (flag != 0) {
        hi = (((u64)dy << 4) + 8ULL) << 32;
    } else {
        hi = (u64)dy << 36;
    }
    *(u64 *)(env + 0x20) = lo | hi;
}
