/* @orig func_00154B90 0x00154B90 */
#include "ps2types.h"
#include "game/camera.h"

extern Camera *g_camera; /* D_001F1AA0 */

/**
 * camera_project_points - project `count` 3D points through cam->mvp_matrix (+0x00) to GS screen space.
 *
 * Writes 20-byte records {s32 sx, sy, sz; f32 inv_w; s32 clipped} to `dst_points`.
 * Clips against cam->near_limit (+0x4AC) and GS screen bounds [0x400, 0xC00].
 * Returns 1 if every point was clipped, 0 if at least one point is visible.
 * Caller: func_00133980.
 * @orig func_00154B90
 */
s32 camera_project_points(Camera *cam, const f32 *src_points, u8 *dst_points, s32 count, f32 z_bias)
{
    s32 all_clipped = 1;
    s32 i;
    const f32 *m;
    f32 z_near;

    if (cam == NULL) {
        cam = g_camera;
    }

    m = (const f32 *)cam->mvp_matrix;
    z_near = cam->near_limit;

    for (i = 0; i < count; i++) {
        f32 p[4];
        f32 inv_w;
        u8 *out = dst_points + i * 20;
        s32 sx, sy, sz;

        ps2_vmul_mat4x4_v4(p, m, src_points + i * 4);

        inv_w = 1.0f / p[3];
        *(f32 *)(out + 0x0C) = inv_w;

        sx = (s32)(inv_w * p[0]);
        *(s32 *)(out + 0x00) = sx;
        sy = (s32)(inv_w * p[1]);
        *(s32 *)(out + 0x04) = sy;

        if (z_bias != 0.0f) {
            inv_w = 1.0f / (p[3] + z_bias);
        }
        sz = (s32)(inv_w * p[2]);
        *(s32 *)(out + 0x08) = sz;

        if ((p[3] + z_bias) < z_near || (u32)sx < 0x400u || (u32)sx >= 0xC01u || (u32)sy < 0x400u || (u32)sy >= 0xC01u) {
            *(s32 *)(out + 0x10) = 1;
        } else {
            *(s32 *)(out + 0x10) = 0;
            all_clipped = 0;
        }
    }

    return all_clipped;
}
