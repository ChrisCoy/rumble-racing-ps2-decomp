/* @orig func_0011F608 0x0011F608 */
#include "ps2types.h"

/*
 * Packs an unpacked floating-point representation into an IEEE-754 single-precision float.
 * The input struct/array param_1 contains:
 *   param_1[0]: float classification/type (0/1: denorm/special, 2: zero, 4: inf/nan, etc.)
 *   param_1[1]: sign bit (0 or 1)
 *   param_1[2]: exponent (signed integer)
 *   param_1[3]: mantissa
 */
f32 __pack_f(u32 *param_1) {
    u32 type;
    u32 sign;
    s32 exp;
    u32 mant;
    u32 packed_exp;
    u32 res;

    type = param_1[0];
    packed_exp = 0;
    sign = param_1[1];
    mant = param_1[3];

    if (type < 2) {
        packed_exp = 0xff;
        mant |= 0x100000;
    } else if (type == 4) {
        packed_exp = 0xff;
        mant = 0;
    } else if (type == 2) {
        mant = 0;
    } else if (mant != 0) {
        exp = (s32)param_1[2];
        if (exp < -0x7e) {
            s32 shift = -0x7e - exp;
            mant >>= shift;
            if (shift >= 0x1a) {
                mant = 0;
            }
            mant >>= 7;
        } else {
            packed_exp = exp + 0x7f;
            if (exp > 0x7f) {
                packed_exp = 0xff;
                mant = 0;
            } else {
                if ((mant & 0x7f) == 0x40) {
                    if ((mant & 0x80) != 0) {
                        mant += 0x40;
                    }
                } else {
                    mant += 0x3f;
                }
                if ((s32)mant >= 0) {
                    mant >>= 7;
                } else {
                    mant >>= 1;
                    packed_exp++;
                    mant >>= 7;
                }
            }
        }
    }

    res = (mant & 0x7fffff) | ((packed_exp & 0xff) << 23) | (sign << 31);
    return *(f32 *)&res;
}
