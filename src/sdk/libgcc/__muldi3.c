/* @orig func_0011DDA0 0x0011DDA0 */
#include "ps2types.h"

u64 __muldi3(u64 a, u64 b)
{
    u32 a_lo = (u32)a;
    u32 a_hi = (u32)(a >> 32);
    u32 b_lo = (u32)b;
    u32 b_hi = (u32)(b >> 32);
    u64 p = (u64)a_lo * (u64)b_lo;
    u32 hi = (u32)(p >> 32) + a_lo * b_hi + a_hi * b_lo;
    return ((u64)hi << 32) | (u32)p;
}
