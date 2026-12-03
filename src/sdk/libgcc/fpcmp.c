/* @orig func_0011FF10 0x0011FF10 */
#include "ps2types.h"

/*
 * func_0011FF10 (original name: fpcmp)
 *
 * Compares two single-precision floating point numbers by converting
 * or decomposing them via func_0011F718 and performing comparison via func_0011FDF8.
 * Takes f32 in $f12 and $f13, returns comparison result in $v0.
 */

extern void __unpack_f(const f32 *val, void *dst);
extern s32 __fpcmp_parts_f(const void *a, const void *b);

s32 fpcmp(f32 a, f32 b) {
    u8 buf_a[16];
    u8 buf_b[16];
    f32 temp_a;
    f32 temp_b;

    temp_a = a;
    temp_b = b;

    __unpack_f(&temp_a, buf_a);
    __unpack_f(&temp_b, buf_b);

    return __fpcmp_parts_f(buf_a, buf_b);
}
