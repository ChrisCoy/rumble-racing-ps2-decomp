#include "ps2types.h"

extern f32 tanf(f32 x);
extern f32 math_atanf(f32 x); /* func_001641D0 */

/* Scales a perspective FOV angle by ratio `num / den`: 0.5 * atan(num * tan(fov * 0.5) / den). */
f32 camera_scale_fov(f32 fov, f32 num, f32 den)
{
    f32 half = 0.5f;
    f32 tan_half = tanf(fov * half);
    f32 scaled = math_atanf((num * tan_half) / den);
    return scaled * half;
}
