#include "ps2types.h"

struct FxWaveNode {
    u8 pad0[0x20];
    u32 flags;          /* 0x20: bit 31 = dead */
    f32 outer_radius;   /* 0x24 */
    f32 inner_radius;   /* 0x28 */
    f32 ring_offset;    /* 0x2c */
    u32 color_rgba;     /* 0x30 */
    f32 alpha;          /* 0x34 */
    f32 alpha_rate;     /* 0x38 */
    f32 expand_rate;    /* 0x3c */
};

/*
 * fx_wave_update (@orig func_001D77A0)
 *
 * Expands the outer/inner radii by expand_rate * dt and fades alpha by
 * alpha_rate * dt. Marks bit 31 (dead) in flags once alpha drops below zero;
 * otherwise repacks the 8-bit alpha into the top byte of color_rgba.
 */
void fx_wave_update(struct FxWaveNode *wave, f32 dt)
{
    f32 outer;
    f32 inner;
    f32 alpha;

    outer = wave->outer_radius + wave->expand_rate * dt;
    wave->outer_radius = outer;
    inner = outer + wave->ring_offset;
    wave->inner_radius = inner;
    if (inner < 0.0f) {
        wave->inner_radius = 0.0f;
    }

    alpha = wave->alpha + wave->alpha_rate * dt;
    wave->alpha = alpha;
    if (alpha < 0.0f) {
        wave->alpha = 0.0f;
        wave->flags |= 0x80000000;
    } else {
        u32 alpha_byte = (u32)(s32)(wave->alpha * 255.0f);
        wave->color_rgba = (wave->color_rgba & 0x00FFFFFF) | (alpha_byte << 24);
    }
}
