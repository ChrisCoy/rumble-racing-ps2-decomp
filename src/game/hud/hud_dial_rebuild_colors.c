#include "ps2types.h"

#define HUD_DIAL_SEGMENTS 12

/*
 * hud_dial_rebuild_colors (@orig func_001D4AF0)
 *
 * Linearly interpolates 12 pairs of RGBA vertex colors (+0x3C0) across the
 * dial from start color (+0x5D0) to end color (+0x5E0).
 */
void hud_dial_rebuild_colors(u8 *dial)
{
    const f32 *start = (const f32 *)(dial + 0x5d0);
    const f32 *end = (const f32 *)(dial + 0x5e0);
    union { u32 u; f32 f; } inv_n;
    f32 step[4], cur[4];
    f32 *dst = (f32 *)(dial + 0x3c0);
    s32 i;

    inv_n.u = 0x3daaaaabu; /* 1.0f / 12.0f */
    for (i = 0; i < 4; i++) {
        step[i] = (end[i] - start[i]) * inv_n.f;
        cur[i] = start[i] + step[i];
    }
    for (i = 0; i < HUD_DIAL_SEGMENTS; i++) {
        dst[0] = cur[0]; dst[1] = cur[1]; dst[2] = cur[2]; dst[3] = cur[3];
        dst[4] = cur[0]; dst[5] = cur[1]; dst[6] = cur[2]; dst[7] = cur[3];
        dst += 8;
        cur[0] += step[0]; cur[1] += step[1]; cur[2] += step[2]; cur[3] += step[3];
    }
}
