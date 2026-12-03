/* @orig func_001201A8 0x001201A8 */
#include "ps2types.h"

/*
 * Original name: fptodp
 * Address: 0x001201A8
 *
 * Converts a single-precision floating point value to double precision
 * (software floating point / internal format decomposition and re-composition).
 */

extern void __unpack_f(f32 *input, void *output); /* func_0011F718 */
extern u64 __make_dp(u32 arg0, u32 arg1, u32 arg2, u64 arg3); /* func_0011F580 */

u64 fptodp(f32 val) {
    u32 buf[4];
    f32 in = val;

    __unpack_f(&in, buf);

    /*
     * buf[3] undergoes a 64-bit shift: (u64)buf[3] << 30
     * which MIPS expresses as dsll32 $a3, $a3, 0 followed by dsrl $a3, $a3, 2.
     */
    return __make_dp(buf[0], buf[1], buf[2], ((u64)buf[3]) << 30);
}
