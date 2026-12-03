/* @orig func_0011FF60 0x0011FF60 */
#include "ps2types.h"

/*
 * Callee in the runtime/softfloat library (converts internal representation to float).
 */
extern f32 __pack_f(void *sp);

/*
 * func_0011FF60 (sitofp)
 *
 * Converts a signed 32-bit integer to a single-precision float (software float conversion).
 * Prepares a structure/tuple on the stack:
 *   sp[0] = type / classification (3: normal, 2: zero)
 *   sp[1] = sign (0 or 1)
 *   sp[2] = exponent (initialized to 30 / 0x1E)
 *   sp[3] = normalized mantissa
 * Special cases INT_MIN (0x80000000) directly returning -2^31 as float (0xCF000000).
 */
f32 sitofp(s32 val)
{
    struct {
        s32 type;
        u32 sign;
        s32 exp;
        u32 mantissa;
    } num;

    num.type = 3;
    num.sign = (u32)val >> 31;

    if (val == 0) {
        num.type = 2;
    } else {
        num.exp = 30;
        if (num.sign != 0) {
            if ((u32)val == 0x80000000U) {
                union {
                    u32 u;
                    f32 f;
                } ret;
                ret.u = 0xCF000000U; /* -2147483648.0f */
                return ret.f;
            }
            num.mantissa = (u32)(-val);
        } else {
            num.mantissa = (u32)val;
        }

        while (num.mantissa <= 0x3FFFFFFFU) {
            num.mantissa <<= 1;
            num.exp--;
        }
    }

    return __pack_f(&num);
}
