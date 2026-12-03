/* @orig func_0012B980 0x0012B980 */
#include "ps2types.h"
#include "engine/graphics/text.h"

extern u8 fptoui(f32 val);
extern void text_gradient_update_stops(TextState *state); /* func_0012B0B0 */
extern TextManager *g_text_manager; /* D_001E9AB0 */

/**
 * text_set_gradient_stop - set gradient stop `idx` (low 8 bits used; the draw state holds 6) of the draw state:
 * position `position` and the colour `colors[0..3]` (RGBA in 0.0 .. 1.0) converted to bytes (* 255), then
 * text_gradient_update_stops refreshes the reciprocal intervals. Takes effect when gradient mode is on
 * (text_set_gradient_mode).
 * @orig func_0012B980
 */
void text_set_gradient_stop(u32 idx, const f32 *colors, f32 position) {
    TextState *state = &g_text_manager->state;
    TextGradientStop *stop = (TextGradientStop *)((u8 *)state + (idx & 0xff) * 12 + __builtin_offsetof(TextState, gradient_stops));
    stop->position = position;
    stop->rgba[0] = fptoui(colors[0] * 255.0f);
    stop->rgba[1] = fptoui(colors[1] * 255.0f);
    stop->rgba[2] = fptoui(colors[2] * 255.0f);
    stop->rgba[3] = fptoui(colors[3] * 255.0f);
    text_gradient_update_stops(state);
}
