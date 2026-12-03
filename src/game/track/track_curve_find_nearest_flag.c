#include "ps2types.h"

extern s16 track_curve_find_nearest(const f32 *pos); /* func_00163A20 */

/*
 * Finds the nearest track spline point to `pos` and, if `out_flag` is non-NULL,
 * stores that point's flag byte (+0x1E in the 'Curv' table). Returns the index.
 */
s32 track_curve_find_nearest_flag(const f32 *pos, u32 *out_flag)
{
    s32 index = track_curve_find_nearest(pos);
    if (out_flag != NULL) {
        u8 *curv = *(u8 **)GP32(0x7CC);
        *out_flag = *(u8 *)(curv + (index << 4) + 0x1E);
    }
    return index;
}
