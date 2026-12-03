/* @orig func_00129380 0x00129380 */
#include "ps2types.h"
#include "engine/graphics/text.h"

void text_render_string(TextFont *font, TextState *state, const s8 *str);

/* Callee declarations */
extern f32 text_measure_width(TextFont *font, TextState *state, const s8 *str);                 /* func_00129FE0 */
extern s32 text_layout_wrapped(TextFont *font, TextState *state, s32 do_render, const s8 *str); /* func_0012A060 */
extern u32 text_gradient_color(TextState *state, f32 inv_w, f32 inv_h, f32 u, f32 v);                 /* gradient colour */

/* Colour palette at $gp-0x7cb0 (0x1E9A40), 32-bit colour words */
#define PALETTE(i) (*(u32 *)(ps2_gp - 0x7cb0 + ((s32)(i) << 2)))

/* Pointer to the 16384-entry sine table (one full turn), kept in a $gp slot; cos is the same table 0x1000 entries later. */
#define SIN_TABLE_16384 (*(const f32 **)(ps2_gp + 0x954))

/* GS XYZ2-style packed vertex: x | y<<16 in the low word, 0x00FFFFFF in the high word */
static inline u64 pack_xy(s32 x, s32 y)
{
    return (u64)(u32)(x | (y << 16)) | ((u64)0x00FFFFFFu << 32);
}

/**
 * text_render_string - append the GS vertex data of one string to the open batch of `font` (text_batch_begin).
 * `state` is the draw state (str == NULL uses state->text). Per glyph the batch gets (RGBAQ colour, UV, XYZ) groups:
 * mode 0 (sprites): 5 quadwords = colour, UV0, XY0, UV1, XY1; mode 1 (triangle strips, used with a gradient or a
 * rotation): 12 quadwords = four corners of (colour, UV, XY). batch_count counts the glyphs; the cursor advances.
 *
 * Steps: with wrapping on and no string the work goes to text_layout_wrapped (which calls back here per line); a drop
 * shadow (TEXT_FLAG_SHADOW) renders the string once more first with shadow_color / shadow_color_word / shadow_dx/dy and the
 * flag cleared; alignment uses text_measure_width and flags (1 right, 2 centre, 4 custom_align_x; 0x100 / 0x200 / 0x400
 * vertical, custom_align_y); a rotation (radians, state->rotation) turns the pen direction and glyph corners through the
 * 16384-entry sine table at *($gp+0x954); positions become GS 12.4 coordinates inside the area_x/y/width/height box with
 * the 1792 / 2048 GS offsets and `aspect`. In the string, control byte 1 + index selects palette colour `index`, control
 * byte 2 returns to the default colour; spaces advance the pen but emit nothing; characters without a glyph are skipped.
 * @orig func_00129380
 */
void text_render_string(TextFont *font, TextState *state, const s8 *str)
{
    f32 scale_x, scale_y, adv_scale;
    f32 align_x = 0.0f, align_y = 0.0f;
    f32 step_x, step_y;
    f32 width = 0.0f;
    s32 have_width = 0;
    f32 cur_x, cur_y;
    f32 sin_v = 0.0f, cos_v = 0.0f;
    f32 inv_w = 0.0f, inv_h = 0.0f;
    f32 dist_u, dist_v;
    u32 default_color, color;
    u64 *pkt;

    if (state->wrap_enabled != 0 && str == NULL) {
        text_layout_wrapped(font, state, 1, NULL);
        return;
    }

    /* Shadow pass: draw once with the shadow colour/offset, then restore. */
    if (state->flags & TEXT_FLAG_SHADOW) {
        s8  saved_col = state->color_index;
        f32 saved_color = state->color_f32;
        f32 saved_x   = state->x;
        f32 saved_y   = state->y;

        state->color_index = state->shadow_color;
        state->color_f32 = state->shadow_color_f32;
        state->x = state->x + state->shadow_dx;
        state->y = state->y + state->shadow_dy;
        state->flags &= 0xFFFEFFFF;

        text_render_string(font, state, str);

        state->color_index = saved_col;
        state->color_f32 = saved_color;
        state->x = saved_x;
        state->y = saved_y;
        state->flags |= TEXT_FLAG_SHADOW;
    }

    if (str == NULL)
        str = (const s8 *)state->text;

    scale_x = state->scale_x;
    scale_y = state->scale_y;
    step_x = 16.0f * ((f32)state->area_width * scale_x);
    step_y = 16.0f * (state->aspect * ((f32)state->area_height * scale_y));

    /* Horizontal alignment (low byte of flags) */
    if (*(u8 *)&state->flags != 0) {
        u32 flags;
        width = text_measure_width(font, state, str);
        have_width = 1;
        flags = state->flags;
        if (flags & TEXT_FLAG_ALIGN_RIGHT)
            align_x = 1.0f;
        else if (flags & TEXT_FLAG_ALIGN_CENTER)
            align_x = 0.5f;
        else if (flags & TEXT_FLAG_ALIGN_CUSTOM)
            align_x = state->custom_align_x;
    }

    /* Vertical alignment: checked even when the low flag byte is zero */
    {
        u32 flags = state->flags;
        if (flags & 0xFF00) {
            if (flags & TEXT_FLAG_VALIGN_BOTTOM)
                align_y = 1.0f;
            else if (flags & TEXT_FLAG_VALIGN_MIDDLE)
                align_y = 0.5f;
            else if (flags & TEXT_FLAG_VALIGN_CUSTOM)
                align_y = state->custom_align_y;
        }
    }

    cur_y = state->y;
    cur_x = state->x;
    if (state->rotation != 0.0f) {
        const f32 *trig = SIN_TABLE_16384;
        s32 ang = (s32)(2607.5945f * state->rotation);     /* 0x4522F983 = 16384 / (2*pi) */
        f32 r;
        sin_v = trig[ang & 0x3FFF];
        cos_v = trig[(ang + 0x1000) & 0x3FFF];
        if (align_x != 0.0f) {
            f32 t;
            width = text_measure_width(font, state, str);
            t = width * align_x;
            have_width = 1;
            cur_x -= cos_v * t;
            cur_y += sin_v * t;
        }
        r = (font->line_height * scale_y) * align_y;
        cur_x -= sin_v * r;
        cur_y -= cos_v * r;
    } else {
        if (align_x != 0.0f) {
            width = text_measure_width(font, state, str);
            have_width = 1;
            cur_x -= width * align_x;
        }
        cur_y -= (font->line_height * scale_y) * align_y;
    }

    /* Screen space (x16 fixed point), GS offset 2048-224*aspect / 1792 */
    {
        f32 aspect = state->aspect;
        f32 base_y = 2048.0f - 224.0f * aspect;
        f32 off_y  = aspect * (cur_y * (f32)state->area_height);
        cur_x = 16.0f * ((f32)state->area_x + (1792.0f + cur_x * (f32)state->area_width));
        cur_y = 16.0f * ((base_y + off_y) + (f32)state->area_y * aspect);
    }

    dist_u = 0.0f;
    dist_v = 0.0f;          /* never advanced in the original (sp+0xD4) */
    adv_scale = state->advance_scale;

    if (state->gradient_mode != 0) {
        if (!have_width && state->gradient_mode != 0)
            width = text_measure_width(font, state, str);
        inv_w = 1.0f / (width / scale_x);
        inv_h = 1.0f / font->line_height;
    }

    if (*(u8 *)&state->color_index == TEXT_COLOR_DEFAULT)
        default_color = state->color;
    else
        default_color = PALETTE(*(u8 *)&state->color_index);

    pkt = (u64 *)font->packet_cursor;
    color = default_color;

    for (;;) {
        TextGlyph *glyph;
        s8 ch = *str;
        f32 adv_x, adv_y, adv;

        if (ch == 2) {
            color = default_color;
            str += 1;
        } else if (ch == 1) {
            color = PALETTE(str[1]);      /* lb: signed index */
            str += 2;
        }

        ch = *str;
        if (ch == 0)
            break;

        /* explicit base + offset: `font->glyphs[c]` makes GCC fold the 0x186B0 base differently (not matching) */
        glyph = *(TextGlyph **)((u8 *)font + __builtin_offsetof(TextFont, glyphs) + ((u32)(u8)ch << 2));
        if (glyph == NULL) {
            str++;
            continue;
        }

        adv_x = glyph->x_offset * step_x;
        adv_y = glyph->y_offset * step_y;

        if (ch != 0x20) {
            u8 mode = font->batch_mode;
            if (mode == 0) {
                f32 x0 = cur_x + adv_x;
                f32 y0 = cur_y + adv_y;
                pkt[0] = (u64)color;
                pkt[1] = (u64)glyph->uv[0];
                pkt[2] = pack_xy((s32)x0, (s32)y0);
                pkt[3] = (u64)glyph->uv[3];
                pkt[4] = pack_xy((s32)(x0 + glyph->width * step_x), (s32)(y0 + glyph->height * step_y));
                pkt += 5;
                font->batch_count++;
            } else if (mode == 1) {
                s32 x0, y0, x1, y1, x2, y2, x3, y3;
                u32 c0, c1, c2, c3;

                if (state->rotation != 0.0f) {
                    f32 gw = glyph->width, gh = glyph->height;
                    f32 ox = glyph->x_offset, oy = glyph->y_offset;
                    f32 fx0 = cur_x + (sin_v * oy + cos_v * ox) * step_x;
                    f32 fy0 = cur_y + (cos_v * oy - sin_v * ox) * step_y;
                    f32 fx1 = fx0 + (cos_v * gw) * step_x;
                    f32 fy1 = fy0 + (-sin_v * gw) * step_y;
                    f32 dx  = (sin_v * gh) * step_x;
                    f32 dy  = (cos_v * gh) * step_y;
                    x0 = (s32)fx0;        y0 = (s32)fy0;
                    x1 = (s32)fx1;        y1 = (s32)fy1;
                    x2 = (s32)(fx0 + dx); y2 = (s32)(fy0 + dy);
                    x3 = (s32)(fx1 + dx); y3 = (s32)(fy1 + dy);
                } else {
                    f32 fx0 = cur_x + adv_x;
                    f32 fy0 = cur_y + adv_y;
                    f32 fx1 = fx0 + glyph->width * step_x;
                    f32 fy1 = fy0 + glyph->height * step_y;
                    x0 = (s32)fx0; y0 = (s32)fy0;
                    x3 = (s32)fx1; y3 = (s32)fy1;
                    x1 = x3; y1 = y0;
                    x2 = x0; y2 = y3;
                }

                if (state->gradient_mode != 0) {
                    if (state->gradient_mode & 4) {
                        f32 u = 0.5f * glyph->width + (dist_u + glyph->x_offset);
                        f32 v = 0.5f * glyph->height + (dist_v + glyph->y_offset);
                        c0 = text_gradient_color(state, inv_w, inv_h, u, v);
                        c1 = c2 = c3 = c0;
                    } else {
                        f32 u0 = dist_u + glyph->x_offset;
                        f32 v0 = dist_v + glyph->y_offset;
                        f32 u1 = u0 + glyph->width;
                        f32 v1 = v0 + glyph->height;
                        c0 = text_gradient_color(state, inv_w, inv_h, u0, v0);
                        c1 = text_gradient_color(state, inv_w, inv_h, u1, v0);
                        c2 = text_gradient_color(state, inv_w, inv_h, u0, v1);
                        c3 = text_gradient_color(state, inv_w, inv_h, u1, v1);
                    }
                } else {
                    c0 = c1 = c2 = c3 = color;
                }

                pkt[0]  = (u64)c0;
                pkt[1]  = (u64)glyph->uv[0];
                pkt[2]  = pack_xy(x0, y0);
                pkt[3]  = (u64)c1;
                pkt[4]  = (u64)glyph->uv[1];
                pkt[5]  = pack_xy(x1, y1);
                pkt[6]  = (u64)c2;
                pkt[7]  = (u64)glyph->uv[2];
                pkt[8]  = pack_xy(x2, y2);
                pkt[9]  = (u64)c3;
                pkt[10] = (u64)glyph->uv[3];
                pkt[11] = pack_xy(x3, y3);
                pkt += 12;
                font->batch_count++;
            } else {
                font->batch_count++;
            }
        }

        /* Advance the pen (spaces included); every glyph accumulates dist_u */
        adv = adv_scale * (*(u8 *)&state->fixed_advance != 0 ? state->fixed_advance_width : glyph->advance);
        dist_u += adv;
        if (state->rotation != 0.0f) {
            cur_x += step_x * (cos_v * adv);
            cur_y += step_y * (-sin_v * adv);
        } else {
            cur_x += adv * step_x;
        }
        str++;
    }

    font->packet_cursor = (u8 *)pkt;
}
