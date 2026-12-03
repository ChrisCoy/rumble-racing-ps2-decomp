/* @orig func_0011EDE0 0x0011EDE0 */
#include "ps2types.h"

/*
 * Decoded floating-point representation structure used by software FP routines.
 * Size: 0x20 bytes (or at least 0x18 used).
 * 0x00: type/class (0/1: zero/denorm/NaN, 2: inf/zero?, 3: normal, 4: inf?)
 * 0x04: sign (0 or 1)
 * 0x08: exponent
 * 0x10: mantissa / significand (64-bit)
 */
struct FloatUnpack {
    s32 type;
    u32 sign;
    s32 exp;
    s32 pad0c;
    u64 mant;
    u64 pad18;
};

extern u64 __muldi3(u64 a, u64 b);
extern u64 __pack_d(const void *src);
extern void __unpack_d(u64 *val, void *out);

/*
 * dpmul - Software double-precision floating-point multiplication (or unpacked FP mul)
 */
u64 dpmul(u64 a, u64 b) {
    u64 a_val = a;
    u64 b_val = b;
    struct FloatUnpack fa;
    struct FloatUnpack fb;
    struct FloatUnpack res;
    void *out_ptr;

    __unpack_d(&a_val, &fa);
    __unpack_d(&b_val, &fb);

    out_ptr = &res;

    if (fa.type < 2) {
        fa.sign = (fa.sign ^ fb.sign) ? 1 : 0;
        out_ptr = &fa;
    } else if (fb.type >= 2) {
        if (fa.type == 4) {
            if (fb.type == 2) {
                return __pack_d((void *)0x001FD080);
            }
            fa.sign = (fa.sign ^ fb.sign) ? 1 : 0;
            out_ptr = &fa;
        } else if (fb.type == 4) {
            if (fa.type == 2) {
                return __pack_d((void *)0x001FD080);
            }
            fb.sign = (fa.sign ^ fb.sign) ? 1 : 0;
            out_ptr = &fb;
        } else if (fa.type == 2) {
            fa.sign = (fa.sign ^ fb.sign) ? 1 : 0;
            out_ptr = &fa;
        } else if (fb.type == 2) {
            fb.sign = (fa.sign ^ fb.sign) ? 1 : 0;
            out_ptr = &fb;
        } else {
            /* Both are finite normal numbers (type 3) */
            u64 mask = 0xFFFFFFFFULL;
            u64 a_lo = fa.mant & mask;
            u64 b_lo = fb.mant & mask;
            u64 a_hi = fa.mant >> 32;
            u64 b_hi = fb.mant >> 32;

            u64 p0 = __muldi3(b_lo, a_lo);
            u64 p1 = __muldi3(b_hi, a_lo);
            u64 p2 = __muldi3(b_lo, a_hi);
            u64 p3 = __muldi3(b_hi, a_hi);

            u64 mid = p1 + p2;
            u64 lo = p0 + (mid << 32);
            u64 hi = ((mid < p1) ? 1ULL << 32 : 0ULL) | ((lo < p0) ? 1ULL : 0ULL);
            hi += (mid >> 32) & mask;
            hi += p3;

            s32 exp = fa.exp + fb.exp + 4;
            u32 sign = ((fa.sign ^ fb.sign) != 0) ? 1 : 0;

            res.sign = sign;
            res.exp = exp;

            while (hi > (0xFFFFFFFFFFFFFFFFULL >> 3)) {
                res.exp++;
                if ((s32)(hi & 1) != 0) {
                    lo = (lo >> 1) | 0x8000000000000000ULL;
                }
                hi >>= 1;
            }

            while (hi <= (0xFFFFFFFFFFFFFFFFULL >> 4)) {
                hi <<= 1;
                if (lo & 0x8000000000000000ULL) {
                    hi |= 1;
                }
                res.exp--;
                lo <<= 1;
            }

            if ((hi & 0xFF) == 0x80) {
                if ((hi & 0x100) != 0) {
                    hi += 0x80;
                } else if (lo != 0) {
                    hi += 0x80;
                }
            }

            res.mant = hi;
            res.type = 3;
            out_ptr = &res;
        }
    } else {
        fb.sign = (fa.sign ^ fb.sign) ? 1 : 0;
        out_ptr = &fb;
    }

    return __pack_d(out_ptr);
}
