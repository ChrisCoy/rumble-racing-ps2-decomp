/* @orig func_00120140 0x00120140 */
#include "ps2types.h"

/* libgcc fp-bit unpacked float */
typedef struct {
    s32 fclass;     /* 0x00 */
    u32 sign;       /* 0x04 */
    s32 normal_exp; /* 0x08 */
    u32 fraction;   /* 0x0c */
} fp_number_type;

extern void __unpack_f(const f32 *packed, fp_number_type *dst); /* __unpack_f */
extern f32  __pack_f(fp_number_type *src);                    /* __pack_f (result in $f0) */

/* __negsf2: soft-float negation: unpack, flip sign, repack. */
f32 __negsf2(f32 value) {
    fp_number_type n;
    f32 packed[4];
    packed[0] = value;
    __unpack_f(packed, &n);
    n.sign = !n.sign;
    return __pack_f(&n);
}
