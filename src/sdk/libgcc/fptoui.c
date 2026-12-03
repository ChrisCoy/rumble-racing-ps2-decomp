/* @orig func_001200A8 0x001200A8 */
#include "ps2types.h"

/*
 * Callee func_0011F718: decomposes a float into components / classification.
 * Takes a pointer to the input float (at sp + 0x10) and a pointer to an output
 * structure/buffer (at sp + 0x00).
 */
extern void __unpack_f(f32 *input, void *output);

/*
 * func_001200A8 (fptoui):
 * Converts a floating-point number to an unsigned 32-bit integer.
 */
u32 fptoui(f32 val) {
    struct {
        u32 type;
        s32 sign;
        s32 exp;
        u32 mantissa;
    } decomposed;
    f32 input = val;

    __unpack_f(&input, &decomposed);

    if (decomposed.type <= 2) {
        return 0;
    }

    if (decomposed.sign != 0) {
        return 0;
    }

    if (decomposed.type != 4) {
        if (decomposed.exp < 0) {
            return 0;
        }
        if (decomposed.exp < 32) {
            if (decomposed.exp < 31) {
                return decomposed.mantissa >> (30 - decomposed.exp);
            }
            return decomposed.mantissa << (decomposed.exp - 30);
        }
    }

    return 0xFFFFFFFF;
}
