/* @orig func_0010AD70 0x0010AD70 */
#include "ps2types.h"

extern u64 __floatdidf(u64 val); /* func_0011D5C0 */
extern u64 dpadd(u64 a, u64 b); /* func_0011ED20 */

/*
 * Converts a 64-bit integer to a double-precision (or soft-float) representation,
 * normalizing the value, assembling IEEE-754 components, and passing to helper routines.
 */
u64 itof(s64 val) {
    u64 sign = 0;
    s64 exp = 0;
    u64 abs_val;
    u64 res;

    if (val == 0) {
        return 0;
    }

    if (val < 0) {
        abs_val = (u64)-val;
        sign = 0x8000000000000000ULL;
    } else {
        abs_val = (u64)val;
    }

    if (abs_val != 1) {
        do {
            exp++;
            abs_val = (s64)abs_val >> 1;
        } while (abs_val != 1);
    }

    if (exp < 0x35) {
        s32 shift = (s32)(0x40 - exp);
        val = (s64)((u64)val << shift) >> 12;
    }

    res = sign | ((u64)(exp + 0x3FF) << 52) | (u64)val;

    if ((s64)res < 0) {
        u64 arg = (res >> 1) | ((u64)val & 1);
        u64 ret = __floatdidf(arg);
        return dpadd(ret, ret);
    } else {
        return __floatdidf(res); /* original passes res itself (a0 unchanged) */
    }
}
