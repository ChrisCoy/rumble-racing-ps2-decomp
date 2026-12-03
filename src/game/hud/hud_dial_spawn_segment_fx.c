#include "ps2types.h"

typedef struct Vec4 {
    f32 x, y, z, w;
} Vec4;

typedef struct HudDialPopupDesc {
    u8 pad_00[0x50];
    Vec4 start_color;   /* 0x590 */
    Vec4 end_color;     /* 0x5a0 */
    u8 pad_70[0x14];
    u32 tex_handle;     /* 0x5c4 */
} HudDialPopupDesc;

extern void hud_text_pool_spawn(void *pool, void *desc); /* func_001D63E0 */

/*
 * hud_dial_spawn_segment_fx (@orig func_001D4A60)
 *
 * Spawns a fading segment-glow popup in `pool` positioned at dial segment
 * `seg_idx`, copying the segment's color with alpha fading from 0.2f to 0.0f.
 */
void hud_dial_spawn_segment_fx(u8 *dial, void *pool, s32 seg_idx)
{
    f32 *seg_pos = (f32 *)(dial + seg_idx * 0x10);
    f32 *pool_f = (f32 *)pool;
    HudDialPopupDesc *desc = (HudDialPopupDesc *)(dial + 0x540);
    Vec4 *seg_color = (Vec4 *)(dial + seg_idx * 0x20 + 0x3c0);

    *(f32 *)(dial + 0x5b8) = (*(f32 *)(dial + 0x5f4) + seg_pos[0]) - pool_f[6];
    *(f32 *)(dial + 0x5bc) = (*(f32 *)(dial + 0x5f8) + seg_pos[1]) - pool_f[7];

    desc->start_color = *seg_color;
    desc->start_color.w = 0.2f;
    desc->end_color = desc->start_color;
    desc->end_color.w = 0.0f;
    desc->tex_handle = *(u32 *)(dial + 0x608);

    hud_text_pool_spawn(pool, desc);
}
