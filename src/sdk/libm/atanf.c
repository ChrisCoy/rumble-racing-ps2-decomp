/* @orig func_00115968 0x00115968 */
#include "ps2types.h"

extern f32 libm_fabsf(f32);

extern f32 D_001E7010[];
extern f32 D_001E701C;
extern f32 D_001E7020[];
extern f32 D_001E702C;
extern f32 D_001E7030[];

/*
 * func_00115968 - Single-precision arctangent (atanf)
 * Approximates atan(x) using argument reduction and polynomial evaluation.
 */
f32 atanf(f32 x) {
    union {
        f32 f;
        s32 i;
        u32 u;
    } conv;
    s32 hx;
    u32 ix;
    s32 id;
    f32 z, z2, s1, s2;

    conv.f = x;
    hx = conv.i;
    ix = (u32)hx & 0x7FFFFFFF;

    if (ix > 0x507FFFFF) {
        if (ix > 0x7F800000) {
            return x + x; /* NaN */
        }
        if (hx > 0) {
            return D_001E701C + D_001E702C; /* pi/2 */
        }
        return -D_001E701C - D_001E702C; /* -pi/2 */
    }

    if (ix <= 0x3EDFFFFF) { /* |x| < 0.4375 */
        if (ix <= 0x30FFFFFF) {
            if (1.0f < x + 1.0e30f) {
                return x;
            }
        }
        id = -1;
    } else {
        x = libm_fabsf(x); /* fabsf(x) */
        if (ix <= 0x3F97FFFF) { /* |x| < 1.1875 */
            if (ix <= 0x3F2FFFFF) { /* |x| < 0.6875 */
                id = 0;
                x = (2.0f * x - 1.0f) / (2.0f + x);
            } else {
                id = 1;
                x = (x - 1.0f) / (x + 1.0f);
            }
        } else {
            if (ix <= 0x401BFFFF) { /* |x| < 2.4375 */
                id = 2;
                x = (x - 1.5f) / (1.0f + 1.5f * x);
            } else {
                id = 3;
                x = -1.0f / x;
            }
        }
    }

    z = x * x;
    z2 = z * z;

    s1 = z2 * (D_001E7030[1] + z2 * (D_001E7030[3] + z2 * (D_001E7030[5] + z2 * (D_001E7030[7] + z2 * D_001E7030[9]))));
    s2 = z * (D_001E7030[0] + z2 * (D_001E7030[2] + z2 * (D_001E7030[4] + z2 * (D_001E7030[6] + z2 * (D_001E7030[8] + z2 * D_001E7030[10])))));

    if (id < 0) {
        x = x - x * (s2 + s1);
    } else {
        x = D_001E7010[id] - ((x * (s2 + s1) - D_001E7020[id]) - x);
        if (hx < 0) {
            x = -x;
        }
    }

    return x;
}
