/* @orig func_0011F718 0x0011F718 */
#include "ps2types.h"

/*
 * __unpack_f (libgcc fp-bit)
 *
 * Unpacks an IEEE-754 single-precision float into a decoded format:
 *   dst[0]: class (0 = quiet NaN, 1 = signaling NaN, 2 = zero, 3 = normalized, 4 = infinity)
 *   dst[1]: sign bit
 *   dst[2]: unbiased exponent (exp - 127)
 *   dst[3]: normalized mantissa or NaN payload
 */
void __unpack_f(const u32 *src, u32 *dst)
{
    u32 raw = *src;
    u32 frac = raw & 0x7FFFFF;
    u32 exp = (raw >> 23) & 0xFF;

    dst[1] = raw >> 31;

    if (exp == 0) {
        dst[0] = 2;
        return;
    }

    if (exp == 255) {
        if (frac == 0) {
            dst[0] = 4;
            return;
        }

        if (frac & 0x100000) {
            dst[0] = 1;
        } else {
            dst[0] = 0;
        }
        dst[3] = frac;
        return;
    }

    dst[3] = (frac << 7) | 0x40000000;
    dst[2] = exp - 127;
    dst[0] = 3;
}
