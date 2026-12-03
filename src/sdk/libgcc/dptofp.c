/* @orig func_0011F5B0 0x0011F5B0 */
#include "ps2types.h"

/*
 * Callee declarations:
 * func_0011EA40 unpacks/decodes a 64-bit float/double representation into an intermediate format.
 * func_00120178 packs/converts the intermediate representation into a single-precision float (dptofp).
 */
extern void __unpack_d(const u64 *src, void *dst);
extern f32 __make_fp(u32 a0, u32 a1, u32 a2, u32 a3);

/*
 * func_0011F5B0: dptofp (Double Precision to Single Precision Float conversion)
 *
 * Unpacks the 64-bit double precision argument at $a0 into an internal structure on stack,
 * adjusts the exponent / sticky bit rounding information, and converts to single precision float.
 */
f32 dptofp(u64 val) {
    u64 input = val;
    struct {
        u32 w0;
        u32 w1;
        u32 w2;
        u32 pad;
        u64 exp_flags;
    } temp;

    __unpack_d(&input, &temp);

    s32 exp = (s32)((temp.exp_flags << 2) >> 32);
    u32 sticky = ((temp.exp_flags & 0x3FFFFFFF) != 0) ? 1 : 0;
    u32 flags = exp | sticky;

    return __make_fp(temp.w0, temp.w1, temp.w2, flags);
}
