/* @orig func_0011D4D0 0x0011D4D0 */
#include "ps2types.h"

/*
 * func_0011D4D0 (__fixunsdfdi)
 * Converts a 64-bit IEEE-754 double (in soft-float integer representation)
 * to an unsigned 64-bit integer (u64).
 */

extern s32 dpcmp(u64, u64);
extern u64 dpmul(u64, u64);
extern s32 dptoul(u64);
extern u64 __floatdidf(u64);
extern u64 dpadd(u64, u64);
extern u64 dpsub(u64, u64);

u64 __fixunsdfdi(u64 a0) {
    u64 hi_part;
    u64 rem;
    u64 diff;
    u64 lo_part;

    if (dpcmp(a0, 0) < 0) {
        return 0;
    }

    /* 0x3DF0000000000000ULL: 2^32 in double format (or similar scale factor) */
    rem = dpmul(a0, 0x3DF0000000000000ULL);
    hi_part = (u64)(s32)dptoul(rem) << 32;

    if ((s64)hi_part < 0) {
        u64 half = (hi_part >> 1) | (hi_part & 1);
        u64 converted = __floatdidf(half);
        diff = dpsub(a0, dpadd(converted, converted));
    } else {
        diff = dpsub(a0, __floatdidf(hi_part));
    }

    if (dpcmp(diff, 0) < 0) {
        u64 neg_diff = dpsub(0, diff);
        lo_part = (u32)dptoul(neg_diff);
        return hi_part - lo_part;
    } else {
        lo_part = (u32)dptoul(diff);
        return hi_part + lo_part;
    }
}
