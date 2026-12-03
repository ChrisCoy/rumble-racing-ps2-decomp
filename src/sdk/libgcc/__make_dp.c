/* @orig func_0011F580 0x0011F580 */
#include "ps2types.h"

/* libgcc fp-bit unpacked double. */
typedef struct {
    s32 fpClass;   /* 0x00 */
    u32 sign;      /* 0x04 */
    s32 normalExp; /* 0x08 */
    u32 pad;       /* 0x0C */
    u64 fraction;  /* 0x10 */
} FpNumberD;

extern u64 __pack_d(FpNumberD *num);  /* __pack_d */

/* __make_dp: builds an unpacked double on the stack and packs it.
 * NOTE: R5900 ABI passes 'fraction' as one 64-bit $a3 and returns the packed
 * double in 64-bit $v0. */
u64 __make_dp(s32 fpClass, u32 sign, s32 exp, u64 fraction)
{
    FpNumberD num;

    num.fpClass = fpClass;
    num.sign = sign;
    num.normalExp = exp;
    num.fraction = fraction;
    return __pack_d(&num);
}
