/* @orig func_0011F9E0 0x0011F9E0 */
#include "ps2types.h"

/* Forward declarations */
extern void __unpack_f(f32 *src, void *dst);
extern void *_fpadd_parts_f(void *a, void *b, void *out);
extern f32 __pack_f(void *val);

/*
 * func_0011F9E0 (fpadd)
 * Unpacks two floating point operands, performs an addition operation via
 * helper functions on intermediate representations, and packs/converts the
 * result back to a float.
 */
f32 fpadd(f32 a, f32 b) {
    u8 op1[16];
    u8 op2[16];
    u8 res[16];
    f32 temp_a;
    f32 temp_b;

    temp_a = a;
    temp_b = b;

    __unpack_f(&temp_a, op1);
    __unpack_f(&temp_b, op2);

    return __pack_f(_fpadd_parts_f(op1, op2, res));
}
