/* @orig func_001BBCA0 0x001BBCA0 */
#include "ps2types.h"

extern f32 D_001ED7F0[];
extern u8 *D_001ED120;

/**
 * Scans a 2D depth-buffer occlusion sub-region (startX=+0xA4, startY=+0xA8,
 * width=+0xAC, height=+0xB0, 32-byte row stride) against a 24-bit Z threshold
 * computed from `sun_clip[2] / sun_clip[3] + 16`, accumulating weights from
 * D_001ED7F0 and scaling by `*(f32 *)(D_001ED120 + 0x1944)`.
 *
 * @orig func_001BBCA0
 */
f32 fx_sun_calc_visibility(u8 *zbuf_grid, f32 *sun_clip)
{
    u32 threshold;
    f32 visibility_sum;
    s32 y;
    s32 x;

    threshold = (u32)(s32)(sun_clip[2] / sun_clip[3]) + 0x10;
    visibility_sum = 0.0f;
    for (y = *(s32 *)(zbuf_grid + 0xa8); y < *(s32 *)(zbuf_grid + 0xa8) + *(s32 *)(zbuf_grid + 0xb0); y++) {
        u8 *row_z = zbuf_grid + y * 32;
        f32 *row_weights = (f32 *)((u8 *)D_001ED7F0 + y * 32);
        for (x = *(s32 *)(zbuf_grid + 0xa4); x < *(s32 *)(zbuf_grid + 0xa4) + *(s32 *)(zbuf_grid + 0xac); x++) {
            u32 z24 = *(u32 *)(row_z + x * 4) & 0x00FFFFFF;
            if (z24 < threshold) {
                visibility_sum += *(f32 *)((u8 *)row_weights + x * 4);
            }
        }
    }
    return visibility_sum * *(f32 *)(D_001ED120 + 0x1944);
}
