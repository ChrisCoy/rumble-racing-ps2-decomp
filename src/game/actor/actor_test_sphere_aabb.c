/* @orig func_0016DFE0 0x0016DFE0 */
#include "ps2types.h"

/*
 * Checks if a 3D point is within a given distance (radius) of an axis-aligned bounding box (AABB),
 * by calculating the squared distance from the point to the box (min/max bounds)
 * and comparing it to radius^2.
 * The box is defined as center and extents (half-sizes):
 * min = center - extents
 * max = center + extents
 * Depending on flags at offset 0x64, the center and extents are chosen from offset 0x30/0x40
 * or an indexed array at offset 0x70.
 */
s32 actor_test_sphere_aabb(void *obj, f32 *point, f32 radius) {
    f32 box_min[3];
    f32 box_max[3];
    f32 *center;
    f32 *extents;
    f32 dist_sq;
    f32 r_sq;
    f32 p;
    f32 diff;
    u8 *base = (u8 *)obj;

    r_sq = radius * radius;
    dist_sq = 0.0f;

    if (*(u32 *)(base + 0x64) & 1) {
        u32 index = *(u8 *)(base + 0x6F);
        center = (f32 *)(base + index * 16 + 0x70);
        extents = (f32 *)(base + index * 16 + 0x80);
    } else {
        center = (f32 *)(base + 0x30);
        extents = (f32 *)(base + 0x40);
    }

    box_min[0] = center[0] - extents[0];
    box_min[1] = center[1] - extents[1];
    box_min[2] = center[2] - extents[2];

    box_max[0] = center[0] + extents[0];
    box_max[1] = center[1] + extents[1];
    box_max[2] = center[2] + extents[2];

    /* X axis */
    p = point[0];
    if (p < box_min[0]) {
        diff = p - box_min[0];
        dist_sq += diff * diff;
    } else if (p > box_max[0]) {
        diff = p - box_max[0];
        dist_sq += diff * diff;
    }

    /* Y axis */
    p = point[1];
    if (p < box_min[1]) {
        diff = p - box_min[1];
        dist_sq += diff * diff;
    } else if (p > box_max[1]) {
        diff = p - box_max[1];
        dist_sq += diff * diff;
    }

    /* Z axis */
    p = point[2];
    if (p < box_min[2]) {
        diff = p - box_min[2];
        dist_sq += diff * diff;
    } else if (p > box_max[2]) {
        diff = p - box_max[2];
        dist_sq += diff * diff;
    }

    return dist_sq <= r_sq;
}
