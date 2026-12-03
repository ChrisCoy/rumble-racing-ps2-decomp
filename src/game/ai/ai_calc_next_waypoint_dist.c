/* @orig func_001780B0 0x001780B0 */
#include "ps2types.h"

extern s32 ai_pick_next_track_branch(void *car, s32 node_idx); /* func_00177800 */

/**
 * Queries the next waypoint index after `node_idx` via func_00177800, stores it
 * in `*out_next_idx`, and writes the 2D XZ Euclidean distance between the two
 * 32-byte path nodes into `*out_dist`.
 *
 * @orig func_001780B0
 */
void ai_calc_next_waypoint_dist(void *car, s32 node_idx, s16 *out_next_idx, f32 *out_dist)
{
    u8 *nodes;
    u8 *n1;
    u8 *n2;
    f32 dz;
    f32 dx;

    *out_next_idx = (s16)ai_pick_next_track_branch(car, node_idx);
    nodes = *(u8 **)(*(u8 **)((u8 *)car + 0x158) + 0x10);
    n1 = nodes + ((s32)*out_next_idx << 5);
    n2 = nodes + (node_idx << 5);
    dz = *(f32 *)(n1 + 0x0C) - *(f32 *)(n2 + 0x0C);
    dx = *(f32 *)(n1 + 0x04) - *(f32 *)(n2 + 0x04);
    *out_dist = __builtin_sqrtf(dx * dx + dz * dz);
}
