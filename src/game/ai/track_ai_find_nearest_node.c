/* @orig func_00175000 0x00175000 */
#include "ps2types.h"

/*
 * Structure describing items stored in the global array/buffer.
 * Total size is 0x20 (32 bytes).
 */
struct TrackNode {
    f32 pos[3];     /* 0x00: x, y, z */
    u32 pad0C;      /* 0x0C */
    u32 pad10;      /* 0x10 */
    u16 flags;      /* 0x14: at offset 0x14 */
    u16 pad16;      /* 0x16 */
    u16 index;      /* 0x18: sorted/indirect index at offset 0x18 */
    u16 pad1A;      /* 0x1A */
    u32 pad1C;      /* 0x1C */
};

struct TrackData {
    u16 pad00;
    s16 count;      /* 0x02: number of entries */
    struct TrackNode nodes[1]; /* 0x04: array of nodes */
};

extern struct TrackData *D_001F2740;

/*
 * Binary searches for the closest node along the X axis, then performs
 * a bidirectional search expanding outward from the initial match to find
 * the node with minimum weighted 3D Euclidean distance (Y delta weighted by 2.0).
 */
u32 track_ai_find_nearest_node(f32 *point, s32 check_flags)
{
    struct TrackData *data = D_001F2740;
    struct TrackNode *nodes;
    s32 count;
    f32 px, py, pz;
    s32 low, high;
    s32 cur_idx;
    u32 best_idx;
    f32 best_dist;
    s32 step;
    u32 stop_mask;

    if (data == NULL) {
        return 0;
    }

    count = data->count;
    px = point[0];
    py = point[1];
    pz = point[2];
    nodes = data->nodes;

    low = 0;
    high = count - 1;

    /* Binary search along X */
    if (count - 2 > 0) {
        s32 mid_sum = high;
        do {
            s32 mid = (mid_sum < 0 ? mid_sum + 1 : mid_sum) >> 1;
            if (nodes[nodes[mid].index].pos[0] <= px) {
                low = mid;
            } else {
                high = mid;
            }
            mid_sum = low + high;
        } while (low < high - 1);
    }

    /* Initial candidate distance calculation */
    cur_idx = low;
    best_idx = nodes[cur_idx].index;

    if (check_flags != 0 && (nodes[best_idx].flags & 0x10) != 0) {
        best_dist = __builtin_inff();
        best_idx = 0xFFFFFFFF;
    } else {
        f32 dx = nodes[best_idx].pos[0] - px;
        f32 dy = (nodes[best_idx].pos[1] - py) * 2.0f;
        f32 dz = nodes[best_idx].pos[2] - pz;
        best_dist = (dx * dx + dy * dy) + dz * dz;
    }

    /* Bidirectional outward expansion */
    step = 1;
    stop_mask = 0;
    cur_idx += step;

    while (1) {
        s32 stopped = 0;
        if ((u32)cur_idx < (u32)count) {
            u16 cand_node_idx = nodes[cur_idx].index;

            if (check_flags == 0 || (nodes[cand_node_idx].flags & 0x10) == 0) {
                f32 dx = nodes[cand_node_idx].pos[0] - px;
                f32 dx2 = dx * dx;
                f32 dy = 2.0f * (nodes[cand_node_idx].pos[1] - py);

                if (dx2 < best_dist) {
                    f32 dz = nodes[cand_node_idx].pos[2] - pz;
                    /* mula.s / madd.s: dx2 + (dy*dy + dz*dz) */
                    f32 cand_dist = dx2 + (dy * dy + dz * dz);

                    if (cand_dist < best_dist) {
                        best_dist = cand_dist;
                        best_idx = cand_node_idx;
                    }
                } else {
                    stopped = 1;
                }
            }
        } else {
            stopped = 1;
        }

        if (stopped) {
            stop_mask |= 1u << ((u32)step >> 31);
            step = -(step + ((step >> 31) * 2 + 1));       /* alternate side */
        } else if (stop_mask != 0) {
            step = (step >> 31) * 2 + 1;                    /* one side done: keep walking this way */
        } else {
            step = -(step + ((step >> 31) * 2 + 1));       /* alternate side */
        }

        if (stop_mask == 3) {
            return best_idx;
        }

        cur_idx += step;
    }
}
