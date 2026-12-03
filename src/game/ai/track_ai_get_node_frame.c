/* @orig func_00153360 0x00153360 */
#include "ps2types.h"

extern u8 *D_001F2740;
extern u32 track_ai_find_nearest_node(f32 *point, s32 check_flags);
extern s16 ai_cnet_get_next_node(u8 *obj, s32 idx);
extern u8 track_curve_get_point(s32 index, f32 *dest);

void track_ai_get_node_frame(f32 *point, f32 *destPos, f32 *destMat)
{
    u8 *tbl = D_001F2740;
    if (tbl == NULL) {
        s32 i;
        for (i = 0; i < 16; i++) destMat[i] = 0.0f;
        destMat[0] = 1.0f;
        destMat[5] = 1.0f;
        destMat[10] = 1.0f;
        destMat[15] = 1.0f;
        track_curve_get_point(0, destPos);
        return;
    }
    {
        u32 idx = track_ai_find_nearest_node(point, 1);
        const f32 *p0;
        const f32 *p1;
        s16 next_idx;
        f32 dx, dy, dz, dw, inv;
        f32 *c0 = destMat;
        f32 *c1 = destMat + 4;
        f32 *c2 = destMat + 8;

        tbl = D_001F2740;
        p0 = (const f32 *)(tbl + (idx << 5) + 4);
        next_idx = ai_cnet_get_next_node(tbl, (s32)idx);
        tbl = D_001F2740;
        p1 = (const f32 *)(tbl + ((u32)(s32)next_idx << 5) + 4);

        destPos[0] = p0[0];
        destPos[1] = p0[1];
        destPos[2] = p0[2];
        destPos[3] = 1.0f;

        dx = p1[0] - destPos[0];
        dy = p1[1] - destPos[1];
        dz = p1[2] - destPos[2];
        dw = 1.0f - destPos[3];
        inv = ps2_rsqrtf_rz(((dx * dx + dy * dy) + dz * dz) + dw * dw);
        c2[0] = dx * inv;
        c2[1] = dy * inv;
        c2[2] = dz * inv;
        c2[3] = dw * inv;

        c1[0] = 0.0f;
        c1[1] = 1.0f;
        c1[2] = 0.0f;
        c1[3] = 0.0f;

        c0[0] = c1[1] * c2[2] - c1[2] * c2[1];
        c0[1] = c1[2] * c2[0] - c1[0] * c2[2];
        c0[2] = c1[0] * c2[1] - c1[1] * c2[0];
        c0[3] = 0.0f;
    }
}
