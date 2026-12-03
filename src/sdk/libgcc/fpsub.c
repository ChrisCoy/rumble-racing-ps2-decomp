/* @orig func_0011FA38 0x0011FA38 */
#include "ps2types.h"

/*
 * Callee declarations:
 * Soft-float helper / unpack / pack library routines.
 * func_0011F718: unpacks/converts a float at $a0 into an internal representation at $a1.
 * func_0011F7A8: adds/combines two unpacked floats ($a0, $a1) into $a2 or returns a pointer/descriptor.
 * func_0011F608: packs the internal representation into a float / final result.
 */
extern void __unpack_f(f32 *val, void *unpacked);
extern void *_fpadd_parts_f(void *a, void *b, void *res);
extern f32 __pack_f(void *unpacked);

/*
 * func_0011FA38 (fpsub):
 * Software floating-point subtraction: unpacks both operands,
 * toggles the sign bit of the second operand (xori with 1),
 * calls the add routine (func_0011F7A8), and packs the result (func_0011F608).
 */
f32 fpsub(f32 a, f32 b) {
    u32 unpacked_a[4];
    u32 unpacked_b[4];
    u32 res[4];
    f32 val_a;
    f32 val_b;

    val_a = a;
    val_b = b;

    __unpack_f(&val_a, unpacked_a);
    __unpack_f(&val_b, unpacked_b);

    unpacked_b[1] ^= 1;

    return __pack_f(_fpadd_parts_f(unpacked_a, unpacked_b, res));
}
