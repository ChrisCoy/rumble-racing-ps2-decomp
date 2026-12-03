/* @orig func_00120178 0x00120178 */
#include "ps2types.h"

/* libgcc fp-bit unpacked float. */
typedef struct {
    s32 fpClass;   /* 0x00 */
    u32 sign;      /* 0x04 */
    s32 normalExp; /* 0x08 */
    u32 fraction;  /* 0x0C */
} FpNumberF;

extern f32 __pack_f(FpNumberF *num);  /* __pack_f (result in $f0) */

/* __make_fp: builds an unpacked float on the stack and packs it. */
f32 __make_fp(s32 fpClass, u32 sign, s32 exp, u32 fraction)
{
    FpNumberF num;

    num.fpClass = fpClass;
    num.sign = sign;
    num.normalExp = exp;
    num.fraction = fraction;
    return __pack_f(&num);
}
