/* @orig func_0011A3C0 0x0011A3C0 */
#include "ps2types.h"

u64 _ulp(u64 x)
{
    s32 exp_hi = (s32)(((u32)(x >> 32) & 0x7ff00000u) + 0xfcc00000u);
    if (exp_hi > 0) {
        return (u64)(u32)exp_hi << 32;
    }
    s32 neg_e = (-exp_hi) >> 20;
    if (neg_e < 20) {
        return (u64)(u32)(0x00080000 >> neg_e) << 32;
    }
    s32 k = neg_e - 20;
    u32 lo = (k < 31) ? (1u << (31 - k)) : 1u;
    return (u64)lo;
}
