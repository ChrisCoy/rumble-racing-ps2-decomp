/* @orig func_0011F7A8 0x0011F7A8 */
#include "ps2types.h"

/*
 * Structure representing an unpacked floating-point number (or fp parts).
 * CodeWarrior / Metrowerks software floating-point library helper: _fpadd_parts
 *
 * type:
 *   0, 1: special / zero / NaN?
 *   2: infinity / special
 *   3: normalized number
 *   4: NaN
 */
struct FpParts {
    s32 type;   /* 0x00 */
    s32 sign;   /* 0x04 */
    s32 exp;    /* 0x08 */
    u32 mant;   /* 0x0c */
};

extern struct FpParts D_001FD098;

/*
 * func_0011F7A8 (_fpadd_parts)
 * Adds two unpacked floating point representations (a and b) and stores the result in dest.
 */
struct FpParts *_fpadd_parts_f(struct FpParts *a, struct FpParts *b, struct FpParts *dest) {
    s32 a_type = a->type;

    if ((u32)a_type < 2) {
        return a;
    }

    s32 b_type = b->type;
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
        return (struct FpParts *)0x001FD098;
    }

    if (b_type == 4) {
        return b;
    }

    if (b_type == 2) {
        if (a_type != 2) {
            return a;
        }
        /* Both are infinity: copy a to dest, sign is a->sign & b->sign */
        *(u64 *)dest = *(u64 *)a;
        *((u64 *)dest + 1) = *((u64 *)a + 1);
        dest->sign = a->sign & b->sign;
        return dest;
    }

    if (a_type == 2) {
        return b;
    }

    s32 a_exp = a->exp;
    s32 b_exp = b->exp;
    u32 a_mant = a->mant;
    u32 b_mant = b->mant;

    s32 exp_diff = a_exp - b_exp;
    s32 abs_diff = (exp_diff < 0) ? -exp_diff : exp_diff;

    s32 a_sign;
    s32 b_sign;

    if (abs_diff < 0x20) {
        if (b_exp < a_exp) {
            a_sign = a->sign;
            b_sign = b->sign;
            do {
                b_mant = (b_mant >> 1) | (b_mant & 1);
                b_exp++;
            } while (b_exp < a_exp);
        } else {
            b_sign = b->sign;
            if (a_exp < b_exp) {
                s32 shift = b_exp - a_exp;
                do {
                    a_mant = (a_mant >> 1) | (a_mant & 1);
                    shift--;
                } while (shift != 0);
                a_exp = b_exp;
            }
            a_sign = a->sign;
        }
    } else {
        if (b_exp < a_exp) {
            a_sign = a->sign;
            b_mant = 0;
            b_sign = b->sign;
        } else {
            a_exp = b_exp;
            b_sign = b->sign;
            a_mant = 0;
            a_sign = a->sign;
        }
    }

    u32 sum_mant = a_mant + b_mant;
    if (a_sign == b_sign) {
        dest->sign = a_sign;
        dest->exp = a_exp;
        dest->mant = sum_mant;
    } else {
        s32 diff_mant;
        /* fp-bit: a->sign ? -a + b : a - b  (0x11F918: bnez a->sign -> t2-t3 = b-a, else t3-t2 = a-b) */
        if (a_sign != 0) {
            diff_mant = b_mant - a_mant;
        } else {
            diff_mant = a_mant - b_mant;
        }

        if (diff_mant >= 0) {
            dest->exp = a_exp;
            dest->mant = diff_mant;
            dest->sign = 0;
        } else {
            dest->exp = a_exp;
            dest->mant = -diff_mant;
            dest->sign = 1;
        }

        sum_mant = dest->mant;
        while (sum_mant - 1 <= 0x3FFFFFFE) {
            sum_mant <<= 1;
            dest->mant = sum_mant;
            dest->exp--;
        }
    }

    dest->type = 3;
    if ((s32)sum_mant < 0) {
        dest->mant = (sum_mant >> 1) | (sum_mant & 1);
        dest->exp++;
    }

    return dest;
}
