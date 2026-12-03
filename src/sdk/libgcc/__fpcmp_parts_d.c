/* @orig func_0011F1F0 0x0011F1F0 */
#include "ps2types.h"

/*
 * Decompiled floating point class / parts representation comparison helper (__fpcmp_parts_d).
 * Compares two double-precision floating-point components/parts structures.
 *
 * Structure layout:
 *   +0x00: u32 type (0: NaN/uninit, 1: NaN, 2: zero, 3: normal, 4: infinity)
 *   +0x04: s32 sign (0: positive, non-zero: negative)
 *   +0x08: s32 exponent
 *   +0x10: u64 mantissa
 */
struct FloatPartsDouble {
    u32 type;
    s32 sign;
    s32 exp;
    u32 _pad;
    u64 mant;
};

/*
 * func_0011F1F0 (__fpcmp_parts_d)
 * Compares two decomposed double structures and returns:
 *   1 if unordered (NaNs), or based on sign comparison
 *  -1 / 0 / 1 ordering result
 */
s32 __fpcmp_parts_d(const struct FloatPartsDouble *a, const struct FloatPartsDouble *b) {
    u32 type_a = a->type;
    u32 type_b;

    if (type_a < 2) {
        return 1;
    }

    type_b = b->type;
    if (type_b < 2) {
        return 1;
    }

    if (type_a == 4) {
        if (type_b == 4) {
            return b->sign - a->sign;
        }
        return (a->sign == 0) ? 1 : -1;
    }

    if (type_b == 4) {
        return (b->sign == 0) ? -1 : 1;
    }

    if (type_a == 2) {
        if (type_b == 2) {
            return 0;
        }
        return (b->sign != 0) ? 1 : -1;
    }

    if (type_b == 2) {
        return (a->sign == 0) ? 1 : -1;
    }

    if (a->sign != b->sign) {
        return (a->sign == 0) ? 1 : -1;
    }

    if (a->exp > b->exp) {
        return (a->sign == 0) ? 1 : -1;
    }

    if (a->exp < b->exp) {
        return (a->sign == 0) ? -1 : 1;
    }

    if (b->mant < a->mant) {
        return (a->sign == 0) ? 1 : -1;
    }

    if (a->mant < b->mant) {
        return (a->sign == 0) ? -1 : 1;
    }

    return 0;
}
