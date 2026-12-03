/* @orig func_00115C10 0x00115C10 */
#include "ps2types.h"

f32 libm_copysignf(f32 mag, f32 sign)
{
    union { f32 f; u32 u; } a, b;
    a.f = mag;
    b.f = sign;
    a.u = (a.u & 0x7fffffffu) | (b.u & 0x80000000u);
    return a.f;
}
