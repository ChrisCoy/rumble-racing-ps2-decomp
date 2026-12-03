/* @orig func_0011FDF8 0x0011FDF8 */
#include "ps2types.h"

/*
 * Original name: __fpcmp_parts_f
 * Address: 0x0011FDF8
 *
 * Compares two decomposed floating-point numbers (parts) represented by a struct:
 *   offset 0: type / class (e.g., 0/1: NaN/uncomparable, 2: zero, 3: normal, 4: infinity)
 *   offset 4: sign (0 = positive, non-zero = negative)
 *   offset 8: exponent (signed int)
 *   offset 12: mantissa (unsigned int)
 *
 * Returns:
 *   1 if unordered / uncomparable (class < 2), or comparison result (+1, 0, -1)
 */

typedef struct FloatParts {
    u32 type;
    u32 sign;
    s32 exp;
    u32 mant;
} FloatParts;

s32 __fpcmp_parts_f(const FloatParts *a, const FloatParts *b) {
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
            return (s32)b->sign - (s32)a->sign;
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

    /* Both are finite, non-zero numbers */
    if (a->sign != b->sign) {
        return (a->sign == 0) ? 1 : -1;
    }

    if (a->exp > b->exp) {
        return (a->sign == 0) ? 1 : -1;
    }
    if (a->exp < b->exp) {
        return (a->sign == 0) ? -1 : 1;
    }

    if (a->mant > b->mant) {
        return (a->sign == 0) ? 1 : -1;
    }
    if (a->mant < b->mant) {
        return (a->sign == 0) ? -1 : 1;
    }

    return 0;
}
