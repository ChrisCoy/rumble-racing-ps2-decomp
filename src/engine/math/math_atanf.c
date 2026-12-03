/* @orig func_001641D0 0x001641D0 */
#include "ps2types.h"

extern const f32 *D_001F2034; /* atan LUT [50, 1000) */
extern const f32 *D_001F2038; /* atan LUT [3, 50) */
extern const f32 *D_001F203C; /* atan LUT [1, 3) */
extern const f32 *D_001F2040; /* atan LUT [0, 1) */

/**
 * math_atanf - fast piecewise lookup-table approximation of atanf(x).
 *
 * Uses four non-uniformly spaced tables over [0, 1), [1, 3), [3, 50), and [50, 1000),
 * saturating to pi/2 for |x| >= 1000.0f.
 * 13 callers (camera_rebuild, etc.).
 * @orig func_001641D0
 */
f32 math_atanf(f32 x) {
    s32 is_negative = 0;
    f32 res;

    if (x < 0.0f) {
        x = -x;
        is_negative = 1;
    }

    if (x >= 1000.0f) {
        res = 1.57079637f; /* PI / 2 */
    } else if (x >= 50.0f) {
        res = D_001F2034[(s32)((x - 50.0f) * 16.384f)];
    } else if (x >= 3.0f) {
        res = D_001F2038[(s32)((x - 3.0f) * 327.68f)];
    } else if (x >= 1.0f) {
        res = D_001F203C[(s32)((x - 1.0f) * 5461.3335f)];
    } else {
        res = D_001F2040[(s32)(x * 16384.0f)];
    }

    if (is_negative != 0) {
        res = -res;
    }

    return res;
}
