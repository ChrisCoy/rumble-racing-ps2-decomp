/* @orig func_001534A0 0x001534A0 */
#include "ps2types.h"

extern u8 *D_001F2740; /* AI waypoint node table */
extern u32 track_ai_find_nearest_node(f32 *point, s32 check_flags);
extern s16 ai_cnet_get_next_node(u8 *table, s32 idx);

/* Computes the unit forward direction along the AI waypoint graph from the node nearest to point. */
s32 track_ai_get_node_dir(f32 *point, f32 *out_dir)
{
    u8 *tbl = D_001F2740;
    u32 idx;
    s16 next_idx;
    const f32 *p0;
    const f32 *p1;
    f32 dx, dy, dz, dw, inv;

    if (tbl == NULL) {
        return 0;
    }

    idx = track_ai_find_nearest_node(point, 1);
    tbl = D_001F2740;
    p0 = (const f32 *)(tbl + (idx << 5) + 4);
    next_idx = ai_cnet_get_next_node(tbl, (s32)idx);
    tbl = D_001F2740;
    p1 = (const f32 *)(tbl + ((u32)(s32)next_idx << 5) + 4);

    dx = p1[0] - p0[0];
    dy = p1[1] - p0[1];
    dz = p1[2] - p0[2];
    dw = 1.0f - 1.0f;
    inv = ps2_rsqrtf_rz((dx * dx + dy * dy) + dz * dz);

    out_dir[0] = dx * inv;
    out_dir[1] = dy * inv;
    out_dir[2] = dz * inv;
    out_dir[3] = dw;
    return 1;
}
