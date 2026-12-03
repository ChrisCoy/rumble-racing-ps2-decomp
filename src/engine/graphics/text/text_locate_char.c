/* @orig func_00129EE0 0x00129EE0 */
#include "ps2types.h"
#include "engine/graphics/text.h"

/**
 * text_locate_char - find `target_char` in `str` (searching from `start_index`) and report where it sits.
 * Walks the string summing glyph advances scaled by advance_scale * scale_x (a fixed advance when the fixed-advance
 * flag is set); characters without a glyph are skipped and do not count. On a hit it returns the character's index and
 * fills whichever of the optional outputs are non-NULL: the width accumulated before it, its own advance, and its glyph
 * x / y offsets (scaled). Returns -1 when not found. Caller: 001A32F0 (UI text cursor placement).
 * @orig func_00129EE0
 */
s32 text_locate_char(TextFont *font, TextState *state, const char *str, s32 start_index, s8 target_char,
                     f32 *out_accum, f32 *out_advance, f32 *out_x_offset, f32 *out_y_offset)
{
    f32 scale;
    f32 accum;
    f32 current_term = 0.0f;
    const char *p;
    TextGlyph *entry;
    s32 found;

    scale = state->advance_scale * state->scale_x;
    accum = 0.0f;
    found = 0;
    p = str + start_index;
    while (*p != '\0') {
        u8 c = (u8)*p;
        entry = font->glyphs[c];
        if (entry != NULL) {
            f32 factor;
            if (*(u8 *)&state->fixed_advance != 0) {
                factor = state->fixed_advance_width;
            } else {
                factor = entry->advance;
            }
            current_term = scale * factor;
            if ((s8)c == target_char) {
                found = 1;
                break;
            }
            accum += current_term;
            start_index++;
        }
        p++;
    }
    if (found) {
        if (out_accum != NULL) {
            *out_accum = accum;
        }
        if (out_advance != NULL) {
            *out_advance = current_term;
        }
        if (out_x_offset != NULL) {
            *out_x_offset = entry->x_offset * scale;
        }
        if (out_y_offset != NULL) {
            *out_y_offset = entry->y_offset * scale;
        }
        return start_index;
    }
    return -1;
}
