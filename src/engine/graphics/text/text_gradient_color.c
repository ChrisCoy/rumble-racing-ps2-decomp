/* @orig func_0012A440 0x0012A440 */
#include "ps2types.h"
#include "engine/graphics/text.h"

/**
 * text_gradient_color - colour of the text gradient at a point of a glyph, as RGBA bytes (r in the low byte).
 * `state` is the draw state: gradient_start / gradient_inv_span turn the horizontal position into 0..1 and the six
 * stops are TextGradientStop (position, rgba, inv_span). `inv_w` / `inv_h` are 1 / (string width) and 1 / line height;
 * `u` / `v` are the glyph-space position, so the sampled fractions are
 *     fracU = inv_span * (u * inv_w - start) (wrapped into 0..1),   fracV = v * inv_h (wrapped into 0..1).
 * gradient_flags bit 0: interpolate between stops 0..3 by fracU; bit 1: interpolate between stops 4 and 5 by fracV
 * (it overwrites bit 0's result when both are set). When neither bit is set the function returns whatever was on its
 * stack (kept: the frame layout is part of the original). Only caller: text_render_string.
 * @orig func_0012A440
 */
u32 text_gradient_color(TextState *state, f32 inv_w, f32 inv_h, f32 u, f32 v) {
    f32 fracU;
    f32 fracV;
    /* Original frame layout (0x20): colour words at sp+0..0xC, result bytes at sp+0x1C. When neither flag bit 0 nor
     * bit 1 is set the original returns whatever stale stack is there, so keep the same slots in memory. */
    volatile struct { s32 c[4]; u8 pad[0xC]; u8 res[4]; } fr;
#define outColor (fr.c)
#define resultBytes (fr.res)
    s32 i;
    fracU = state->gradient_inv_span * (u * inv_w - state->gradient_start);
    fracU = fracU - (f32)(s32)fracU;
    if (fracU < 0.0f) {
        fracU += 1.0f;
    }
    fracV = v * inv_h - (f32)(s32)(v * inv_h);
    if (fracV < 0.0f) {
        fracV += 1.0f;
    }
    if ((state->gradient_flags & 1) != 0) {
        TextGradientStop *kCurr = &state->gradient_stops[0];
        TextGradientStop *kNext = &state->gradient_stops[1];
        for (i = 0; i < 4; i++) {
            if (fracU <= kNext->position) {
                f32 t = kCurr->inv_span * (fracU - kCurr->position);
                if (t == 1.0f) {
                    outColor[0] = kNext->rgba[0];
                    outColor[1] = kNext->rgba[1];
                    outColor[2] = kNext->rgba[2];
                    outColor[3] = kNext->rgba[3];
                } else if (t == 0.0f) {
                    outColor[0] = kCurr->rgba[0];
                    outColor[1] = kCurr->rgba[1];
                    outColor[2] = kCurr->rgba[2];
                    outColor[3] = kCurr->rgba[3];
                } else {
                    outColor[0] = (s32)((f32)kCurr->rgba[0] + t * (f32)(s32)(kNext->rgba[0] - kCurr->rgba[0]));
                    outColor[1] = (s32)((f32)kCurr->rgba[1] + t * (f32)(s32)(kNext->rgba[1] - kCurr->rgba[1]));
                    outColor[2] = (s32)((f32)kCurr->rgba[2] + t * (f32)(s32)(kNext->rgba[2] - kCurr->rgba[2]));
                    outColor[3] = (s32)((f32)kCurr->rgba[3] + t * (f32)(s32)(kNext->rgba[3] - kCurr->rgba[3]));
                }
                break;
            }
            kCurr++;
            kNext++;
        }
    }
    if ((state->gradient_flags & 2) != 0) {
        TextGradientStop *k0 = &state->gradient_stops[4];   /* orig a2 = grad+0x40 */
        TextGradientStop *k1 = &state->gradient_stops[5];   /* orig a1 = grad+0x4C */
        if (fracV == 1.0f) {
            outColor[0] = k1->rgba[0];
            outColor[1] = k1->rgba[1];
            outColor[2] = k1->rgba[2];
            outColor[3] = k1->rgba[3];
        } else if (fracV == 0.0f) {
            outColor[0] = k0->rgba[0];
            outColor[1] = k0->rgba[1];
            outColor[2] = k0->rgba[2];
            outColor[3] = k0->rgba[3];
        } else {
            outColor[0] = (s32)((f32)k0->rgba[0] + fracV * (f32)(s32)(k1->rgba[0] - k0->rgba[0]));
            outColor[1] = (s32)((f32)k0->rgba[1] + fracV * (f32)(s32)(k1->rgba[1] - k0->rgba[1]));
            outColor[2] = (s32)((f32)k0->rgba[2] + fracV * (f32)(s32)(k1->rgba[2] - k0->rgba[2]));
            outColor[3] = (s32)((f32)k0->rgba[3] + fracV * (f32)(s32)(k1->rgba[3] - k0->rgba[3]));
        }
    }
    resultBytes[0] = (u8)outColor[0];
    resultBytes[1] = (u8)outColor[1];
    resultBytes[2] = (u8)outColor[2];
    resultBytes[3] = (u8)outColor[3];
    return (u32)fr.res[0] | ((u32)fr.res[1] << 8) | ((u32)fr.res[2] << 16) | ((u32)fr.res[3] << 24);
}
