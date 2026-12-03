/* @orig func_0011F4A8 0x0011F4A8 */
#include "ps2types.h"

/*
 * Callee func_0011EA40: Decodes/unpacks a double precision floating point number (or 64-bit float representation)
 * into a decomposed structure at $sp (status/type, sign, exponent, mantissa).
 * Original function name: dptoul (convert double-precision float to unsigned long / u32).
 */
extern void __unpack_d(u64 *val, void *out_struct);

/*
 * Decomposed float structure on stack:
 * offset 0x00: u32 type / class (0 = zero, 1 = unnormal, 2 = normal, 3 = infinity, 4 = nan, etc.)
 * offset 0x04: s32 sign
 * offset 0x08: s32 exp (exponent)
 * offset 0x10: u64 mant (mantissa, 64-bit integer)
 */
struct DecodedDouble {
    u32 type;
    s32 sign;
    s32 exp;
    s32 pad;
    u64 mant;
};

/*
 * func_0011F4A8: dptoul - convert double to unsigned 32-bit int
 */
u32 dptoul(u64 val) {
    struct DecodedDouble decoded;
    u64 temp_val;

    temp_val = val;
    __unpack_d(&temp_val, &decoded);

    if (decoded.type == 2 || decoded.type < 2) {
        return 0;
    }

    if (decoded.sign != 0) {
        return 0;
    }

    if (decoded.type != 4) {
        if (decoded.exp < 0) {
            return 0;
        }

        if (decoded.exp < 0x20) {
            if (decoded.exp >= 0x3d) {
                return (u32)(decoded.mant << (decoded.exp - 0x3c));
            } else {
                return (u32)(decoded.mant >> (0x3c - decoded.exp));
            }
        }
    }

    return 0xffffffff;
}
