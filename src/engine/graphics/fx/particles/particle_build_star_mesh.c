/* @orig func_001B7810 0x001B7810 */
#include "ps2types.h"

extern u32 *particle_shape_push_vert(u32 *dst, const u32 *src, u32 val);
extern u32 *particle_shape_begin(s32 index, u32 count);
extern void particle_shape_end(u32 *out);

/*
 * Generates geometric/trigonometric vertex patterns into a buffer.
 * Loops through slices calculating sine/cosine offsets via a lookup table,
 * writing points through func_001B7610.
 */
void particle_build_star_mesh(s32 index, s32 count) {
    u32 *curr = particle_shape_begin(index, (u32)(count * 14));

    for (s32 i = 0; i < count; i++) {
        f32 base_angle = (3.1415927f / (f32)count) * (f32)i + 1.5707964f;
        u32 mode = 2;

        for (s32 step = 0; step < 5; step++) {
            const f32 *trig = *(const f32 * volatile *)(ps2_gp + 0x954);
            f32 scale = (step & 1) ? 0.03125f : 1.0f;
            f32 angle_idx = (base_angle + (f32)step * 1.5707964f) * 2607.5945f;

            s32 idx_cos = ((s32)(angle_idx + 4096.0f)) & 0x3fff;
            s32 idx_sin = ((s32)angle_idx) & 0x3fff;

            f32 pt[3];
            pt[0] = scale * trig[idx_cos];
            pt[1] = scale * trig[idx_sin];
            *(u32 *)&pt[2] = 0;

            curr = particle_shape_push_vert(curr, (const u32 *)pt, mode | 1);
            curr = particle_shape_push_vert(curr, (const u32 *)pt, mode);   /* asm: a2 = t2 (no |1) */
            mode = 0;
        }

        mode = 2;
        s32 step = 0;
        s32 done = 0;
        while (!done) {
            const f32 *trig = *(const f32 * volatile *)(ps2_gp + 0x954);
            if (step == 2) {
                step = 3;
            } else if (step == 4) {
                done = 1;
                step = 2;
            }

            f32 scale = (step & 1) ? 0.03125f : 1.0f;
            f32 angle_idx = (base_angle + (f32)step * 1.5707964f) * 2607.5945f;

            s32 idx_cos = ((s32)(angle_idx + 4096.0f)) & 0x3fff;
            s32 idx_sin = ((s32)angle_idx) & 0x3fff;

            f32 pt[3];
            pt[0] = scale * trig[idx_cos];
            pt[1] = scale * trig[idx_sin];
            *(u32 *)&pt[2] = 0;

            curr = particle_shape_push_vert(curr, (const u32 *)pt, mode | 1);

            if (step == 1) {
                mode = 0;
            }
            step++;
        }
    }

    particle_shape_end(curr);
}
