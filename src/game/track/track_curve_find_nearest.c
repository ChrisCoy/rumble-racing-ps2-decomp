/* @orig func_00163A20 0x00163A20 */
#include "ps2types.h"

/*
 * Finds the nearest point/node index in a spatial structure to a given 3D position.
 * First performs a binary search on the X coordinate, then expands search outward
 * in both directions (+ and - steps) until bounds or distance thresholds terminate.
 */

struct NodeData {
    f32 x;
    f32 y;
    f32 z;
    s16 index;
};

struct SpatialTable {
    u32 unk00;
    u32 unk04;
    u32 count;
    u32 unk0C;
    struct NodeData nodes[];
};

extern struct SpatialTable *D_001F1EBC;

s16 track_curve_find_nearest(const f32 *pos)
{
    /* gp+0x7cc points at the 'Trck' chunk whose first word is the table ('Curv' chunk) */
    struct SpatialTable *table = *(struct SpatialTable **)D_001F1EBC;
    u32 count = table->count;
    struct NodeData *nodes = table->nodes;

    f32 target_x = pos[0];
    f32 target_y = pos[1];
    f32 target_z = pos[2];

    s32 low = 0;
    s32 high = (s32)count - 1;

    if ((s32)count - 2 > 0) {
        do {
            s32 sum = low + high;
            s32 mid = (sum < 0) ? ((sum + 1) >> 1) : (sum >> 1);
            s16 mid_idx = nodes[mid].index;
            if (nodes[mid_idx].x <= target_x) {
                low = mid;
            } else {
                high = mid;
            }
        } while (low < high - 1);
    }

    s16 best_idx = nodes[low].index;
    struct NodeData *best_node = &nodes[best_idx];

    f32 dy = 0.0f;
    if (target_y >= 0.0f) {
        dy = best_node->y - target_y;
    }
    f32 dx = best_node->x - target_x;
    f32 dz = best_node->z - target_z;
    f32 best_dist_sq = ((dx * dx) + (dy * dy)) + (dz * dz);   /* adda dx2,dy2 ; madd +dz*dz */

    s32 step = 1;
    u32 visited_mask = 0;
    u32 current = (u32)low + 1;

    while (1) {
        if (current < count) {
            s16 cur_idx = nodes[current].index;
            struct NodeData *cur_node = &nodes[cur_idx];

            f32 cur_dy = 0.0f;
            if (target_y >= 0.0f) {
                cur_dy = cur_node->y - target_y;
            }

            f32 cur_dx = cur_node->x - target_x;
            f32 dx_sq = cur_dx * cur_dx;

            if (dx_sq < best_dist_sq) {
                f32 cur_dz = cur_node->z - target_z;
                f32 dist_sq = dx_sq + ((cur_dy * cur_dy) + (cur_dz * cur_dz));   /* mula dy,dy ; madd dz,dz ; add */
                if (dist_sq < best_dist_sq) {
                    best_dist_sq = dist_sq;
                    best_idx = cur_idx;
                }

                if (visited_mask != 0) {
                    step = ((step >> 31) * 2) + 1;
                } else {
                    step = -(step + ((step >> 31) * 2) + 1);
                }
            } else {
                visited_mask |= 1 << ((u32)step >> 31);
                step = -(step + ((step >> 31) * 2) + 1);
            }
        } else {
            visited_mask |= 1 << ((u32)step >> 31);
            step = -(step + ((step >> 31) * 2) + 1);
        }

        if (visited_mask == 3) {
            break;
        }

        current = (u32)((s32)current + step);
    }

    return best_idx;
}
