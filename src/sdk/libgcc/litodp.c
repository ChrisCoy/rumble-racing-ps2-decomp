/* @orig func_0011F358 0x0011F358 */
#include "ps2types.h"

/*
 * litodp (long int to double precision / floating point unpacked struct)
 * Converts a 32-bit signed integer to an unpacked floating-point representation,
 * then calls func_0011E910 (likely __normfp or packfp) to normalize/pack it.
 * Special-cases 0 and 0x80000000 (-2147483648).
 */

typedef struct {
    s32 type;       /* 0x00 */
    s32 sign;       /* 0x04 */
    s32 exp;        /* 0x08 */
    s32 pad;        /* 0x0C */
    u64 mantissa;   /* 0x10 */
} FpUnpacked;

extern u64 __pack_d(FpUnpacked *fp);

u64 litodp(s32 val) {
    FpUnpacked fp;

    fp.type = 3;
    fp.sign = (u32)val >> 31;

    if (val == 0) {
        fp.type = 2;
    } else {
        fp.exp = 0x3c;
        if (fp.sign != 0) {
            if ((u32)val == 0x80000000) {
                return 0xc1e0000000000000ULL;
            }
            fp.mantissa = (u32)(-val);
        } else {
            fp.mantissa = (u32)val;
        }

        while (fp.mantissa <= 0x0fffffffffffffffULL) {
            fp.mantissa <<= 1;
            fp.exp--;
        }
    }

    return __pack_d(&fp);
}
