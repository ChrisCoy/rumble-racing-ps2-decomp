/* @orig func_0011D658 0x0011D658 */
#include "ps2types.h"

/*
 * Callee functions (soft-float / double / float conversion helpers):
 * func_0011F358: convert integer/long to double (__floatsidf)
 * func_0011EDE0: double multiply (__muldf3)
 * func_0011ED20: double add (__adddf3)
 * func_0011F5B0: double to single-precision float (__truncdfsf2)
 */
extern u64 litodp(s32); /* func_0011F358 */
extern u64 dpmul(u64, u64); /* func_0011EDE0 */
extern u64 dpadd(u64, u64); /* func_0011ED20 */
extern f32 dptofp(u64); /* func_0011F5B0 */

/*
 * func_0011D658: __floatdisf
 * Converts a 64-bit signed integer (s64) to a 32-bit single-precision float (f32).
 * Implements rounding / bit manipulation to maintain precision before double arithmetic,
 * then truncates the result to float.
 */
f32 __floatdisf(s64 val) {
    u64 hi_dbl;
    u64 lo_dbl;
    const u64 mult_c = 0x40F0000000000000ULL; /* 2^16 as double */
    const u64 adj_c  = 0x41F0000000000000ULL; /* 2^32 as double */

    /*
     * Check if (u64)(val + 0x001FFFFFFFFFFFFFULL) > 0x003FFFFFFFFFFFFEULL
     * and lower 11 bits are non-zero.
     * In asm:
     *   v1 = (u64)-1 >> 11 = 0x001FFFFFFFFFFFFF
     *   v0 = ((u64)-1 << 11) >> 10 = 0x003FFFFFFFFFFFFE
     *   sltu v0, v0, (val + v1)
     */
    if (((u64)val + 0x001FFFFFFFFFFFFFULL) > 0x003FFFFFFFFFFFFEULL) {
        if (((s32)val & 0x7FF) != 0) {
            val |= 0x800;
        }
    }

    /* Convert upper 32 bits to double and multiply by 2^32 (two multiplications by 2^16) */
    hi_dbl = litodp((s32)(val >> 32));
    hi_dbl = dpmul(hi_dbl, mult_c);
    hi_dbl = dpmul(hi_dbl, mult_c);

    /* Convert lower 32 bits (zero-extended to unsigned 32-bit value, represented as signed) */
    lo_dbl = litodp((s32)(u32)val);
    if ((s32)val < 0) {
        lo_dbl = dpadd(lo_dbl, adj_c);
    }

    /* Add high and low parts, then truncate to single-precision float */
    return dptofp(dpadd(hi_dbl, lo_dbl));
}
