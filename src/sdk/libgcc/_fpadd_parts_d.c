/* @orig func_0011EAE0 0x0011EAE0 */
#include "ps2types.h"

/*
 * Floating point internal representation struct used by Metrowerks C runtime.
 * Likely fp_parts / decimal / extended float unpacked struct:
 * offset 0x00: type / class (e.g. 0=zero, 1=unnorm, 2=nan/zero?, 3=normal, 4=inf...)
 * offset 0x04: sign (0 = positive, 1 = negative)
 * offset 0x08: exponent (s32)
 * offset 0x10: mantissa / significand (u64)
 */
struct fp_parts {
    s32 type;
    s32 sign;
    s32 exp;
    s32 pad;
    u64 mant;
};

/*
 * func_0011EAE0 (_fpadd_parts)
 *
 * Adds two unpacked floating-point representations (a0 and a1) and stores
 * the result into a2 (or returns a0 / a1 directly if special values).
 */
struct fp_parts *_fpadd_parts_d(struct fp_parts *a, struct fp_parts *b, struct fp_parts *res) {
    s32 a_type = a->type;
    s32 b_type;
    s32 diff;
    s32 a_sign;
    s32 b_sign;
    s32 a_exp;
    s32 b_exp;
    u64 a_mant;
    u64 b_mant;
    u64 mant_res;
    s64 signed_mant;

    if ((u32)a_type < 2) {
        return a;
    }

    b_type = b->type;
    if ((u32)b_type < 2) {
        return b;
    }

    if (a_type == 4) {
        if (b_type != 4) {
            return a;
        }
        if (a->sign == b->sign) {
            return a;
        }
        /* Returns pointer to a constant (e.g. NaN or error constant at 0x001fd080) */
        return (struct fp_parts *)0x001fd080;
    }

    if (b_type == 4) {
        return b;
    }

    if (b_type == 2) {
        if (a_type != 2) {
            return a;
        }
        /* Both are type 2 */
        res->type = a->type;
        res->sign = a->sign & b->sign;
        res->exp = a->exp;
        res->pad = a->pad;
        res->mant = a->mant;
        return res;
    }

    if (a_type == 2) {
        return b;
    }

    a_exp = a->exp;
    b_exp = b->exp;
    a_mant = a->mant;
    diff = a_exp - b_exp;
    if (diff < 0) {
        diff = -diff;
    }

    b_mant = b->mant;
    if (diff < 0x40) {
        a_sign = a->sign;
        if (b_exp < a_exp) {
            b_sign = b->sign;
            do {
                b_mant = (b_mant >> 1) | (b_mant & 1);
                b_exp++;
            } while (b_exp < a_exp);
        } else {
            b_sign = b->sign;
        }

        if (a_exp < b_exp) {
            s32 shift = b_exp - a_exp;
            do {
                a_mant = (a_mant >> 1) | (a_mant & 1);
                shift--;
            } while (shift != 0);
            a_exp = b_exp;
        }
    } else {
        if (b_exp < a_exp) {
            a_sign = a->sign;
            b_mant = 0;
            b_sign = b->sign;
        } else {
            a_sign = a->sign;
            a_exp = b_exp;
            b_sign = b->sign;
            a_mant = 0;
        }
    }

    if (a_sign == b_sign) {
        mant_res = a_mant + b_mant;
        res->sign = a_sign;
        res->exp = a_exp;
        res->mant = mant_res;
    } else {
        if (a_sign == 0) {
            signed_mant = (s64)(a_mant - b_mant);
        } else {
            signed_mant = (s64)(b_mant - a_mant);
        }

        if (signed_mant >= 0) {
            res->exp = a_exp;
            res->mant = (u64)signed_mant;
            res->sign = 0;
        } else {
            res->exp = a_exp;
            res->mant = (u64)(-signed_mant);
            res->sign = 1;
        }

        mant_res = res->mant;
        /* Normalize mantissa: 0x0fffffffffffffffULL has bits 0..59 set (shifts -1 << 5 >> 4) */
        while (mant_res - 1 < 0x0fffffffffffffffULL) {
            mant_res <<= 1;
            res->mant = mant_res;
            res->exp--;
        }
    }

    res->type = 3;
    /* Check for overflow beyond 61 bits ((-1ULL) >> 3 = 0x1fffffffffffffffULL) */
    if (mant_res > 0x1fffffffffffffffULL) {
        res->mant = (mant_res >> 1) | (mant_res & 1);
        res->exp++;
    }

    return res;
}
