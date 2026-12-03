/* @orig func_00120018 0x00120018 */
#include "ps2types.h"

/*
 * Converts a floating-point number to a signed 32-bit integer (fptosi)
 * using an unpacked float representation filled by func_0011F718.
 * Handles zero, subnormals, normal range shifts, and clamping on overflow/infinity.
 */

struct UnpackedFloat {
    u32 type;     /* 0x00: float class/type (e.g. 0/1/2 = zero/unnormal, 4 = inf/nan) */
    s32 sign;     /* 0x04: sign bit (non-zero if negative) */
    s32 exp;      /* 0x08: exponent */
    u32 mantissa; /* 0x0C: mantissa */
};

extern void __unpack_f(f32 *input, struct UnpackedFloat *output);

s32 fptosi(f32 val) {
    f32 input;
    struct UnpackedFloat unpacked;

    input = val;
    __unpack_f(&input, &unpacked);

    if (unpacked.type <= 2) {
        return 0;
    }

    if (unpacked.type != 4) {
        if (unpacked.exp < 0) {
            return 0;
        }
        if (unpacked.exp < 31) {
            u32 result = unpacked.mantissa >> (30 - unpacked.exp);
            if (unpacked.sign != 0) {
                return -(s32)result;
            }
            return (s32)result;
        }
    }

    if (unpacked.sign != 0) {
        return (s32)0x80000000;
    }
    return 0x7FFFFFFF;
}
