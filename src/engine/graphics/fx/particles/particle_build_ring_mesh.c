#include "ps2types.h"

extern u32 *particle_shape_push_vert(u32 *dst, const u32 *xyz, u32 flags); /* func_001B7610 */
extern u32 *particle_shape_begin(u32 shape_idx, s32 vert_count);           /* func_001B7640 */
extern void particle_shape_end(u32 *out);                                  /* func_001B76F0 */

/*
 * particle_build_ring_mesh (@orig func_001B7710)
 *
 * Generates a prebuilt unit-circle ring triangle-strip packet with `segments`
 * divisions using the 16384-entry sine LUT at gp+0x954.
 */
void particle_build_ring_mesh(u32 shape_idx, s32 segments)
{
    u32 *buf;
    u32 flags;
    s32 i;
    f32 step;
    f32 angle;
    f32 vertex[3];

    buf = particle_shape_begin(shape_idx, (segments + 1) * 2);
    flags = 2;
    step = 6.2831855f / (f32)segments;

    for (i = 0; i <= segments; i++) {
        const f32 *trig = *(const f32 * volatile *)(ps2_gp + 0x954);
        angle = ((f32)i * step) * 2607.5945f;
        vertex[0] = trig[((s32)(angle + 4096.0f)) & 0x3FFF];
        vertex[1] = trig[((s32)angle) & 0x3FFF];
        vertex[2] = 0.0f;

        buf = particle_shape_push_vert(buf, (const u32 *)vertex, flags | 1);
        buf = particle_shape_push_vert(buf, (const u32 *)vertex, flags);
        flags = 0;
    }

    particle_shape_end(buf);
}
