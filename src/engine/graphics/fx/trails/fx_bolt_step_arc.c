#include "ps2types.h"

extern s32 math_rand_next_a(void); /* func_00127ED0 */

#define FX_BOLT_SLOT_FREE 1

/*
 * fx_bolt_step_arc (@orig func_001AA7B0)
 *
 * Advances a single lightning bolt arc by dt: decays lifetime (+0x6C, freeing
 * the slot when <= 0), fades intensity (+0x70 down to 0.2f), and triggers
 * randomized flicker boosts when flicker timer (+0x74) expires.
 */
void fx_bolt_step_arc(u8 *emitter, u8 *arc, f32 dt)
{
    f32 v;
    f32 min_intensity;
    f32 half_period;
    u32 rand_bits;

    if ((*(u32 *)(arc + 0x78) & FX_BOLT_SLOT_FREE) != 0) {
        return;
    }

    v = *(f32 *)(arc + 0x6c) - *(f32 *)(emitter + 0x9c) * dt;
    *(f32 *)(arc + 0x6c) = v;
    if (v <= 0.0f) {
        *(u32 *)(arc + 0x78) |= FX_BOLT_SLOT_FREE;
        *(s32 *)(emitter + 0x88) -= 1;
    }

    min_intensity = 0.2f;
    if (!(*(f32 *)(arc + 0x70) <= min_intensity)) {
        v = *(f32 *)(arc + 0x70) - *(f32 *)(emitter + 0x98) * dt;
        *(f32 *)(arc + 0x70) = v;
        if (v <= min_intensity) {
            *(f32 *)(arc + 0x70) = min_intensity;
        }
    }

    v = *(f32 *)(arc + 0x74) - dt;
    *(f32 *)(arc + 0x74) = v;
    if (v <= 0.0f) {
        half_period = *(f32 *)(emitter + 0x90) / 2.0f;
        rand_bits = ((u32)math_rand_next_a() << 9) >> 9 | 0x3f800000;
        *(f32 *)(arc + 0x74) = half_period + half_period * (*(f32 *)&rand_bits - 1.0f);

        rand_bits = ((u32)math_rand_next_a() << 9) >> 9 | 0x3f800000;
        *(f32 *)(arc + 0x70) = 0.5f + 0.5f * (*(f32 *)&rand_bits - 1.0f);
    }
}
