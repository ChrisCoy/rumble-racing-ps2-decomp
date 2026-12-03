/* @orig func_00154120 0x00154120 */
#pragma GCC optimize("Os")   /* -O1 and -O2 spill: frame 0x30+ */
#include "ps2types.h"

/* Stack layout of the original (frame 0x20): input vector (1, y, 0, uninitialised w) at sp+0, normalised vector at sp+0x10
 * (w passes through). The last pair stays on the stack and 00168580 later copies it uninitialised (tree 00191A80); a leaf with
 * one copy of the reciprocal square root (a loop over the six values) keeps GCC from spilling. */
struct Frame154120 {
    volatile f32 in[4];
    volatile f32 out[4];
};

void camera_build_frustum_planes(u8 *obj)
{
    struct Frame154120 fr;
    u32 k;

    fr.in[0] = 1.0f;
    fr.in[2] = 0.0f;
    for (k = 0; k < 6; k++) {
        f32 y = *(volatile f32 *)(obj + 0x4b8 + (k & 1) * 4);
        f32 q;

        if (k >= 4) {
            y = (4096.0f / *(volatile f32 *)(obj + 0x428)) * y;
        } else if (k >= 2) {
            y = 2.0f * y;
        }
        fr.in[1] = y;
        q = ps2_rsqrtf_rz((1.0f + y * y) + 0.0f);
        fr.out[0] = 1.0f * q;
        fr.out[1] = y * q;
        fr.out[2] = 0.0f;
        *(volatile u32 *)&fr.out[3] = *(volatile u32 *)&fr.in[3];
        *(volatile f32 *)(obj + 0x4c0 + k * 8) = fr.out[1];
        *(volatile f32 *)(obj + 0x4c4 + k * 8) = fr.out[0];
    }
}
