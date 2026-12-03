/* @orig func_00115908 0x00115908 */
#include "ps2types.h"

/* Returns 1 if the 64-bit IEEE 754 double bits represent NaN, 0 otherwise. */
u32 libm_isnand(u64 bits) {
    u32 lo = (u32)bits;
    u32 hi = (u32)(bits >> 32);
    u32 abs_hi = hi & 0x7fffffffU;
    u32 lo_nonzero = (lo | -lo) >> 31;
    return (0x7ff00000U - (abs_hi | lo_nonzero)) >> 31;
}
