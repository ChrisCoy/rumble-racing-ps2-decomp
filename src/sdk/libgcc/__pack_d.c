/* @orig func_0011E910 0x0011E910 */
#include "ps2types.h"

/*
 * Packs an unpacked double-precision floating point representation back into
 * an IEEE 754 64-bit float (u64 bit representation).
 *
 * Struct layout at a0:
 *   +0x00: u32 type/class (0: NaN, 1: Inf/unbounded, 2: Zero, 3: Normal/Denormal, 4: Inf)
 *   +0x04: u32 sign
 *   +0x08: s32 exponent
 *   +0x10: u64 mantissa
 */
u64 __pack_d(const void *src) {
    const u32 *p32 = (const u32 *)src;
    u32 type = p32[0];
    u32 sign = p32[1];
    s32 exp = (s32)p32[2];
    u64 mant = *(const u64 *)((const u8 *)src + 0x10);
    u64 exp_val = 0;

    if (type < 2) {
        exp_val = 0x7FF;
        mant |= 0x0008000000000000ULL;
    } else if (type == 4) {
        exp_val = 0x7FF;
        mant = 0;
    } else if (type == 2) {
        mant = 0;
    } else if (mant != 0) {
        if (exp < -0x3FE) {
            s32 shift = -0x3FE - exp;
            if (shift < 0x39) {
                mant >>= shift;
            } else {
                mant = 0;
            }
            mant >>= 8;
        } else if (exp >= 0x400) {
            exp_val = 0x7FF;
            mant = 0;
        } else {
            exp_val = (u64)(exp + 0x3FF);
            if ((mant & 0xFF) == 0x80) {
                if (mant & 0x100) {
                    mant += 0x80;
                }
            } else {
                mant += 0x7F;
            }

            if (mant > 0x1FFFFFFFFFFFFFFFULL) {   /* (u64)-1 >> 3: fraction >= IMPLICIT_2 (1 << 61) */
                exp_val++;
                mant >>= 1;
            }
            mant >>= 8;
        }
    }

    return (mant & 0x000FFFFFFFFFFFFFULL) |
           ((exp_val & 0x7FFULL) << 52) |
           (((u64)sign) << 63);
}
