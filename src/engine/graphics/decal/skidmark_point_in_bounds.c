/* @orig func_0015EA90 0x0015EA90 */
#include "ps2types.h"

u8 skidmark_point_in_bounds(u8 *obj, f32 a, f32 b)
{
    f32 step = a * b;
    f32 cur;
    if (step == 0.0f) {
        union { u32 u; f32 f; } k;
        k.u = 0x3c23d70au;
        step = k.f;
    }
    cur = *(f32 *)(obj + 0x20);
    if (cur < step) {
        *(f32 *)(obj + 0x20) = 0.0f;
        return 1;
    }
    *(f32 *)(obj + 0x20) = cur - step;
    return 0;
}
