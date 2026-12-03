/* @orig func_00131A50 0x00131A50 */
#include "ps2types.h"

/*
 * Helper matching the original VU0 macro block at 00131A5C..00131A84:
 * computes next = vec + step_dir * dt (vaddax + vmaddx), then vmax(next, target_limit)
 * into out_minmax[0..3] and vmini(next, target_limit) into out_minmax[4..7].
 * Using the VU0 words directly preserves exact VU0 denormal flushing and tie-breaking.
 */
static inline void vu0_step_minmax(f32 dt, const f32 *vec, const f32 *step_dir,
                                   const f32 *target_limit, f32 *out_minmax) {
    s32 i;
    for (i = 0; i < 4; i++) {
        f32 next = vec[i] + step_dir[i] * dt;
        f32 lim = target_limit[i];
        out_minmax[i]     = (next > lim) ? next : lim;
        out_minmax[i + 4] = (next < lim) ? next : lim;
    }
}

/*
 * Integrates vec_out = clamp(vec_out + step_dir * dt, target_limit) component-wise
 * using directional clamping (max when step_dir < 0, min when step_dir > 0), and
 * sets flags bits (28..31) at obj+0x34 when each component reaches target_limit.
 */
void fx_particle_step_vec4_clamp(f32 dt, u8 *obj, const f32 *step_dir, const f32 *target_limit) {
    f32 *vec = (f32 *)(obj + 0x20);
    const s32 *dir_bits = (const s32 *)step_dir;
    const s32 *lim_bits = (const s32 *)target_limit;
    f32 out_minmax[8] __attribute__((aligned(16)));
    u32 flags;
    s32 i;

    vu0_step_minmax(dt, vec, step_dir, target_limit, out_minmax);
    flags = *(u32 *)(obj + 0x34);

    for (i = 0; i < 4; i++) {
        if (dir_bits[i] < 0) {
            vec[i] = out_minmax[i];
        } else if (dir_bits[i] != 0) {
            vec[i] = out_minmax[i + 4];
        }
    }

    if (((s32 *)vec)[0] == lim_bits[0]) flags |= 0x10000000;
    if (((s32 *)vec)[1] == lim_bits[1]) flags |= 0x20000000;
    if (((s32 *)vec)[2] == lim_bits[2]) flags |= 0x40000000;
    if (((s32 *)vec)[3] == lim_bits[3]) flags |= 0x08000000;
    *(u32 *)(obj + 0x34) = flags;
}
