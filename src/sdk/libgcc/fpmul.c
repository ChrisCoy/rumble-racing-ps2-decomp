/* @orig func_0011FAA0 0x0011FAA0 */
#include "ps2types.h"

static inline u64 ps2_multu(u32 a, u32 b) {
    return (u64)a * (u64)b;
}

/*
 * Structure representation for unpacked/intermediate floating-point values
 * used by the soft-float / extended precision math routines in the game engine.
 * Size: 0x10 bytes (4 words)
 */
struct FpUnpacked {
    s32 type;     /* 0x00: class / special type (0, 1, 2 = zero/inf/nan/etc, 3 = normal, 4 = inf) */
    s32 sign;     /* 0x04: sign bit (0 = positive, 1 = negative) */
    s32 exp;      /* 0x08: exponent */
    u32 mant;     /* 0x0C: mantissa */
};

extern void __unpack_f(f32 *val, struct FpUnpacked *dst);
extern f32 __pack_f(struct FpUnpacked *src);

/*
 * func_0011FAA0: Software floating-point multiplication (fpmul)
 * Unpacks two f32 inputs, handles special cases (NaN, Infinity, Zero),
 * performs 64-bit mantissa multiplication, normalizes, rounds, and repacks.
 */
f32 fpmul(f32 a, f32 b) {
    f32 f_a;
    f32 f_b;
    struct FpUnpacked ua;
    struct FpUnpacked ub;
    struct FpUnpacked res;
    struct FpUnpacked *pOut;

    f_a = a;
    f_b = b;

    __unpack_f(&f_a, &ua);
    __unpack_f(&f_b, &ub);

    pOut = &res;

    if (ua.type < 2) {
        ua.sign = (ua.sign ^ ub.sign) != 0;
        pOut = &ua;
    } else if (ub.type < 2) {
        ub.sign = (ua.sign ^ ub.sign) != 0;
        pOut = &ub;
    } else if (ua.type == 4) {
        if (ub.type == 2) {
            return __pack_f((struct FpUnpacked *)0x001FD098);
        }
        ua.sign = (ua.sign ^ ub.sign) != 0;
        pOut = &ua;
    } else if (ub.type == 4) {
        if (ua.type == 2) {
            return __pack_f((struct FpUnpacked *)0x001FD098);
        }
        ub.sign = (ua.sign ^ ub.sign) != 0;
        pOut = &ub;
    } else if (ua.type == 2) {
        ua.sign = (ua.sign ^ ub.sign) != 0;
        pOut = &ua;
    } else if (ub.type == 2) {
        ub.sign = (ua.sign ^ ub.sign) != 0;
        pOut = &ub;
    } else {
        u64 prod = ps2_multu(ua.mant, ub.mant);  /* multu $a0, $v0 */
        u32 hi = (u32)(prod >> 32);
        u32 lo = (u32)prod;
        s32 exp = ua.exp + ub.exp + 2;

        res.sign = (ua.sign ^ ub.sign) != 0;

        if ((s32)hi < 0) {
            exp++;
            /* original (0x11FBD0..): lo is shifted only when a bit carries out of hi,
             * and hi is shifted logically (srl). */
            if (hi & 1) {
                lo = (lo >> 1) | 0x80000000;
            }
            hi = hi >> 1;
        }

        while (hi <= 0x3FFFFFFF) {
            exp--;
            hi = (hi << 1) | (lo >> 31);
            lo = lo << 1;
        }

        if ((hi & 0x7F) == 0x40) {
            if (hi & 0x80) {
                hi += 0x40;
            } else if (lo != 0) {
                hi += 0x40;
            }
        }

        res.exp = exp;
        res.mant = hi;
        res.type = 3;
        pOut = &res;
    }

    return __pack_f(pOut);
}
