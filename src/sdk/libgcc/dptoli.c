/* @orig func_0011F410 0x0011F410 */
#include "ps2types.h"

/*
 * func_0011F410 (dptoli):
 * Converts a double-precision floating-point number (passed as u64/double representation)
 * to a 32-bit signed long integer (double precision to long int).
 * Calls unpacked helper func_0011EA40 to decompose the float into class/sign/exp/mantissa.
 */

struct DecodedDouble {
    s32 type;     /* 0x00: 1=zero, 2=unnormal/denorm?, 4=inf/nan? */
    s32 sign;     /* 0x04: 0 = positive, non-zero = negative */
    s32 exp;      /* 0x08: unbiased exponent */
    s32 pad;      /* 0x0C */
    u64 mant;     /* 0x10: 64-bit mantissa */
};

extern void __unpack_d(u64 *val, struct DecodedDouble *out);

s32 dptoli(u64 val) {
    struct DecodedDouble dec;
    s32 result;

    __unpack_d(&val, &dec);

    /* Check for zero (type == 2 or type < 2) */
    if (dec.type <= 2) {
        return 0;
    }

    if (dec.type != 4) {
        if (dec.exp < 0) {
            return 0;
        }
        if (dec.exp < 31) {
            result = (s32)(dec.mant >> (60 - dec.exp));
            if (dec.sign != 0) {
                result = -result;
            }
            return result;
        }
    }

    /* Overflow / Infinity / NaN / out-of-range clamp */
    if (dec.sign != 0) {
        result = (s32)0x80000000;
    } else {
        result = 0x7FFFFFFF;
    }

    return result;
}
