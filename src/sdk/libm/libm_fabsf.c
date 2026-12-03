/* @orig func_00115D28 0x00115D28 */
#include "ps2types.h"

/* Returns the absolute value of a single-precision float by clearing its sign bit. */
f32 libm_fabsf(f32 x)
{
    union {
        f32 f;
        u32 u;
    } val;

    val.f = x;
    val.u &= 0x7FFFFFFF;
    return val.f;
}
