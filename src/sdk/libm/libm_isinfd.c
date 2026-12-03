/* @orig func_001158C0 0x001158C0 */
#include "ps2types.h"

s32 libm_isinfd(u64 x)
{
    u32 lo = (u32)x;
    u32 hi = (u32)(x >> 32);
    u32 lo_nz = (lo | (u32)-(s32)lo) >> 31;
    u32 mag = (hi & 0x7fffffffu) | lo_nz;
    u32 diff = 0x7ff00000u - mag;
    return (s32)(1u - ((diff | (u32)-(s32)diff) >> 31));
}
