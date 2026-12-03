#include "ps2types.h"

/* Returns the signed shortest angle difference (a - b) wrapped into [-pi, pi]. */
f32 math_angle_diff(f32 a, f32 b)
{
    f32 diff = a - b;
    if (diff < -3.1415927f) {
        diff += 6.2831855f;
    } else if (diff > 3.1415927f) {
        diff -= 6.2831855f;
    }
    return diff;
}
