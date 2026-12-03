/* @orig func_0011D5C0 0x0011D5C0 */
#include "ps2types.h"

/*
 * Callee functions:
 * func_0011F358: int to double (__floatsidf)
 * func_0011EDE0: double multiply (__muldf3)
 * func_0011ED20: double add (__adddf3)
 */
extern u64 litodp(s32 a);
extern u64 dpmul(u64 a, u64 b);
extern u64 dpadd(u64 a, u64 b);

/*
 * func_0011D5C0: __floatdidf (convert 64-bit integer s64 to IEEE-754 64-bit double f64)
 *
 * Deconstructs 64-bit signed integer into high 32 bits and low 32 bits:
 * high is converted to double and multiplied twice by 2^16 (or by 2^32 via two multiplies by 0x40f0000000000000 = 2^16).
 * Note: 0x81e0 << (32 + 15) = 0x81e0 << 47:
 *   In IEEE double format:
 *   0x81e0 << 47 = 0x40f0_0000_0000_0000 (exponent = 0x40f = 1039 -> 2^(1039-1023) = 2^16 = 65536.0).
 *   Two multiplies by 2^16 scales the high 32-bit word by 2^32.
 * The low 32 bits are treated as unsigned: if negative when signed-extended, add 2^32
 * (0x83e0 << 47 = 0x41f0_0000_0000_0000, exponent 0x41f = 1055 -> 2^(1055-1023) = 2^32 = 4294967296.0).
 * Finally, the scaled high and low parts are added together.
 */
/* soft-float: the double's bit pattern is returned in $v0 (never $f0) */
u64 __floatdidf(u64 val) {
    u64 hi;
    u64 lo;
    u64 scale_16 = (u64)0x81e0 << 47; /* 65536.0 */
    u64 scale_32 = (u64)0x83e0 << 47; /* 4294967296.0 */

    hi = litodp((s32)(val >> 32));
    hi = dpmul(hi, scale_16);
    hi = dpmul(hi, scale_16);

    lo = litodp((s32)val);
    if ((s32)val < 0) {
        lo = dpadd(lo, scale_32);
    }

    return dpadd(hi, lo);
}
