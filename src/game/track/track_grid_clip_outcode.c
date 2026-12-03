/* @orig func_001630A0 0x001630A0 */
#include "ps2types.h"

extern u8 *D_001F1EBC;

/**
 * Computes a 4-bit XZ clip outcode mask for `point` against the track spatial
 * grid AABB bounds stored in `*(D_001F1EBC + 0x0C)`:
 *   bit 0: x < min_x, bit 1: x > max_x, bit 2: z < min_z, bit 3: z > max_z.
 *
 * @orig func_001630A0
 */
u32 track_grid_clip_outcode(const f32 *point)
{
    const f32 *bounds = *(const f32 **)(D_001F1EBC + 0x0c);
    f32 x = point[0];
    f32 z = point[2];
    u32 mask = 0u;

    if (x < bounds[8]) {
        mask |= 1u;
    } else if (!(x <= bounds[12])) {
        mask |= 2u;
    }
    if (z < bounds[10]) {
        mask |= 4u;
    } else if (!(z <= bounds[14])) {
        mask |= 8u;
    }
    return mask;
}
