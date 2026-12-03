/* @orig func_00162BE0 0x00162BE0 */
#include "ps2types.h"

/*
 * func_00162BE0
 *
 * Line segment intersection and height difference / clearance check.
 * Checks whether the 2D (x, z) segment between two indexed vertices in a vertex array
 * intersects with the segment (param_3 -> param_4). If so, computes the interpolated
 * y-height difference at the intersection point and validates it against flags and threshold.
 */

struct EdgeDef {
    u16 v0_idx;
    u16 v1_idx;
    u8  height_threshold;
    u8  pad5;
    u8  flags;
    u8  pad7;
};

struct Vertex {
    f32 x;
    f32 y;
    f32 z;
    f32 pad;
};

s32 track_wall_intersect_edge(struct EdgeDef *edge, struct Vertex *vertices, struct Vertex *p0, struct Vertex *p1)
{
    struct Vertex *v0;
    struct Vertex *v1;
    f32 dx1, dz1;
    f32 dx2, dz2;
    f32 cross1, cross2;
    f32 cross3, cross4;
    f32 det;
    f32 diff_y;
    u8 flags;

    v0 = &vertices[edge->v0_idx];
    v1 = &vertices[edge->v1_idx];

    dx1 = v1->x - v0->x;
    dz1 = v1->z - v0->z;

    cross1 = dx1 * (p0->z - v0->z) - dz1 * (p0->x - v0->x);
    cross2 = dx1 * (p1->z - v0->z) - dz1 * (p1->x - v0->x);

    if (cross1 * cross2 > 0.0f) {
        return 0;
    }

    dx2 = p1->x - p0->x;
    dz2 = p1->z - p0->z;

    cross3 = dx2 * (v0->z - p0->z) - dz2 * (v0->x - p0->x);
    cross4 = dx2 * (v1->z - p0->z) - dz2 * (v1->x - p0->x);

    if (cross3 * cross4 > 0.0f) {
        return 0;
    }

    flags = edge->flags;
    if (flags == 0) {
        return 1;
    }

    det = dx1 * dz2 - dx2 * dz1;

    diff_y = (v0->y * (dx2 * (v1->z - p1->z) - dz2 * (v1->x - p1->x)) +
              p1->y * (dx1 * (v1->z - p0->z) - dz1 * (v1->x - p0->x)) +
              p0->y * (dx1 * (p1->z - v1->z) - dz1 * (p1->x - v1->x)) +
              v1->y * ((p1->x - v0->x) * (p0->z - v0->z) - (p0->x - v0->x) * (p1->z - v0->z))) / det;

    if (diff_y > 0.0f) {
        u8 mode = flags & 3;
        if (mode != 0) {
            if (mode == 2) {
                if (diff_y * 32.0f < (f32)(edge->height_threshold + 1)) {
                    return 1;
                }
                return 0;
            }
            if (mode == 1) {
                return 0;
            }
        }
        return 1;
    } else {
        u8 mode = flags & 0x0C;
        if (mode != 0) {
            if (mode == 8) {
                if (diff_y * -32.0f < (f32)(edge->height_threshold + 1)) {
                    return 1;
                }
                return 0;
            }
            if (mode == 4) {
                return 0;
            }
        }
        return 1;
    }
}
