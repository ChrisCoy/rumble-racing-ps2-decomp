#include "ps2types.h"

/*
 * Returns 1 if 3D point `pt` (X, Z) lies strictly inside the XZ AABB of
 * camera trigger zone `zone` (center at +0x10/+0x18, half-extents at +0x20/+0x24).
 */
s32 cam_zone_contains_point(const f32 *pt, const f32 *zone)
{
    f32 ext_x = zone[8]; /* +0x20 */
    f32 cen_x = zone[4]; /* +0x10 */
    f32 pt_x  = pt[0];   /* +0x00 */

    if (pt_x <= cen_x - ext_x) {
        return 0;
    }

    f32 ext_z = zone[9]; /* +0x24 */
    if (!(pt_x < cen_x + ext_x)) {
        return 0;
    }

    f32 cen_z = zone[6]; /* +0x18 */
    f32 pt_z  = pt[2];   /* +0x08 */

    if (pt_z <= cen_z - ext_z) {
        return 0;
    }

    if (!(pt_z < cen_z + ext_z)) {
        return 0;
    }

    return 1;
}
