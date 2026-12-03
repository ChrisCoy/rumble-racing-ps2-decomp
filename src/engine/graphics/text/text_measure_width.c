/* @orig func_00129FE0 0x00129FE0 */
#include "ps2types.h"
#include "engine/graphics/text.h"

/**
 * text_measure_width - width of `str` in screen units for `font` under the draw state `state`.
 * Sum over the characters that have a glyph of (advance_scale * scale_x) * advance, where advance is the glyph's own
 * or, when the draw state has a fixed advance, fixed_advance_width. Characters without a glyph are skipped.
 * @orig func_00129FE0
 */
f32 text_measure_width(TextFont *font, TextState *state, const s8 *str)
{
    f32 factor;
    f32 total;
    s32 c;
    factor = state->advance_scale * state->scale_x;
    total = 0.0f;
    while ((c = *str) != 0) {
        TextGlyph *entry = font->glyphs[(u8)c];
        if (entry != NULL) {
            f32 val;
            if (*(u8 *)&state->fixed_advance != 0) {
                val = state->fixed_advance_width;
            } else {
                val = entry->advance;
            }
            total += factor * val;
        }
        str++;
    }
    return total;
}
