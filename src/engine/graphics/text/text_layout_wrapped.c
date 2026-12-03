/* @orig func_0012A060 0x0012A060 */
#include "ps2types.h"
#include "engine/graphics/text.h"

extern f32 text_measure_width(TextFont *font, TextState *state, const char *str); /* func_00129FE0 */
extern void text_render_string(TextFont *font, TextState *state, const char *str); /* func_00129380 */

/**
 * text_layout_wrapped - word-wrap `text` (NULL = the state's own text buffer) into the wrap box of `state` and,
 * when `do_render`, draw each line with text_render_string. The text is edited in place (a '\0' is planted at each
 * candidate break and put back).
 *
 * Box: state->box_x / box_y (offset) and box_width / box_height (maximum), in screen units. state->x and state->y
 * are taken as fractions of the box and are CONVERTED IN PLACE to absolute positions (box_x + box_width * x,
 * box_y + box_height * y); every line then advances y by font->line_height * state->scale_y. Lines break at a
 * space or '\n' (the break and the spaces after it are dropped) or, for a word wider than the box, at the
 * longest prefix that fits.
 *
 * Returns the number of line breaks made (a single line returns 0, as does an empty box); -1 when not even one
 * character of a word fits the box. With do_render the walk stops, returning the count so far, as soon as the next
 * line would leave the box.
 * @orig func_0012A060
 */
s32 text_layout_wrapped(TextFont *font, TextState *state, s32 do_render, char *text) {
    f32 scale_factor;
    f32 line_height;
    char *line_start;
    char *curr;
    char *last_space;
    s32 line_count;
    char c;
    f32 width_limit = state->box_width;
    f32 height_limit = state->box_height;
    if (width_limit <= 0.0f || height_limit <= 0.0f) {
        return 0;
    }
    scale_factor = font->line_height;
    line_count = 0;
    state->x = state->box_x + width_limit * state->x;
    line_height = scale_factor * state->scale_y;
    state->y = state->box_y + height_limit * state->y;
    if (text == NULL) {
        text = state->text;
    }
    line_start = text;
    curr = text;
    last_space = NULL;
    c = *curr;
    while (1) {
        if (c == ' ' || c == '\n' || c == '\0') {
            f32 measured_w;
            *curr = '\0';
            measured_w = text_measure_width(font, state, line_start);
            if (measured_w <= state->box_width) {
                *curr = c;
                if (*curr == '\0') {
                    if (do_render != 0) {
                        text_render_string(font, state, line_start);
                    }
                    return line_count;
                }
                last_space = curr;
                if (*curr == '\n') {
                    *curr = '\0';
                    if (do_render != 0) {
                        text_render_string(font, state, line_start);
                    }
                    *curr = c;
                    line_count++;
                    state->y += line_height;
                    line_start = curr;
                    if (do_render != 0 &&
                        (state->y + line_height >
                         state->box_y + state->box_height)) {
                        return line_count;
                    }
                    while ((c = *line_start) != '\0') {
                        if (c == ' ' || c == '\n') {
                            line_start++;
                        } else {
                            break;
                        }
                    }
                    curr = line_start - 1;
                    last_space = NULL;
                }
            } else {
                *curr = c;
                if (last_space == NULL) {
                    s32 len = (s32)(curr - line_start) - 1;
                    while (len > 0) {
                        char *sub_curr = line_start + len;
                        c = *sub_curr;
                        *sub_curr = '\0';
                        measured_w = text_measure_width(font, state, line_start);
                        if (measured_w <= state->box_width) {
                            if (do_render != 0) {
                                text_render_string(font, state, line_start);
                            }
                            line_count++;
                            state->y += line_height;
                            if (do_render != 0 &&
                                (state->y + line_height >
                                 state->box_y + state->box_height)) {
                                return line_count;
                            }
                            line_start = line_start + len;
                            *sub_curr = c;
                            curr = line_start; /* 0012A314: por $s1, $s0, $zero */
                            break;
                        }
                        *sub_curr = c;
                        len--;
                    }
                    if (len <= 0) {
                        return -1;
                    }
                } else {
                    c = *last_space;
                    *last_space = '\0';
                    if (do_render != 0) {
                        text_render_string(font, state, line_start);
                    }
                    *last_space = c;
                    line_count++;
                    state->y += line_height;
                    line_start = last_space;
                    if (do_render != 0 &&
                        (state->y + line_height >
                         state->box_y + state->box_height)) {
                        return line_count;
                    }
                    while ((c = *line_start) != '\0') {
                        if (c == ' ' || c == '\n') {
                            line_start++;
                        } else {
                            break;
                        }
                    }
                    curr = line_start - 1;
                    last_space = NULL;
                }
            }
        }
        curr++;
        c = *curr;
    }
}
