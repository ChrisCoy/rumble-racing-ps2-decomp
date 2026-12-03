#ifndef READABLE_TEXT_H
#define READABLE_TEXT_H
/*
 * Text / font manager layout (the object behind g_text_manager, D_001E9AB0, $gp-0x7C40).
 *
 * TYPES ONLY, on purpose: ps2tr/compiler.py maps readable names back to func_X / D_X in the main source file but
 * not in headers, so this header must never declare g_text_manager or any other aliased symbol. Every .c file keeps
 * its own `extern TextManager *g_text_manager;`.
 *
 * Offsets were established from the setters/getters, text_draw / text_render_string / text_layout_wrapped and
 * text_manager_init (see memory/READABILITY.md > Subsystem notes). Fields nobody has proven are `unk_XX` / `_unk_XX`.
 * Every named field is pinned with a _Static_assert, so a wrong guess here fails to compile instead of drifting.
 */
#include "ps2types.h"

/* TextState.color_index value meaning "use the colour word TextState.color" instead of a palette entry. */
#define TEXT_COLOR_DEFAULT 0x12

/* Byte i (0..3 = r, g, b, a) of the default colour word of manager `mgr`'s draw state. */
#define TEXT_COLOR_BYTE(mgr, i) (((u8 *)&(mgr)->state.color)[i])

/* TextState.flags: low byte = horizontal alignment, 0xFF00 = vertical, 0x10000 = drop shadow */
#define TEXT_FLAG_ALIGN_RIGHT   0x001
#define TEXT_FLAG_ALIGN_CENTER  0x002
#define TEXT_FLAG_ALIGN_CUSTOM  0x004
#define TEXT_FLAG_VALIGN_BOTTOM 0x100
#define TEXT_FLAG_VALIGN_MIDDLE 0x200
#define TEXT_FLAG_VALIGN_CUSTOM 0x400
#define TEXT_FLAG_SHADOW        0x10000

#define TEXT_FONT_SLOTS   10    /* fonts[] and queue groups */
#define TEXT_QUEUE_ENTRIES 256  /* queued strings per font; the count word follows the entries */

/* One gradient colour stop (text_set_gradient_stop writes position and the RGBA bytes). */
typedef struct TextGradientStop {
    f32 position;       /* 0x00 */
    u8  rgba[4];        /* 0x04 colour * 255 */
    f32 inv_span;       /* 0x08 1 / (next.position - position), text_gradient_update_stops */
} TextGradientStop;     /* 0x0C */

/*
 * Draw state. The manager embeds the live one; text_draw copies it into every queued entry, so a queued entry is
 * exactly one TextState (0x1C4 bytes) with the string in `text`.
 */
typedef struct TextState {
    f32 gradient_start;                     /* 0x00 gradient extent, init 0 */
    f32 gradient_end;                       /* 0x04 init 1.0 */
    f32 gradient_inv_span;                  /* 0x08 1 / (end - start), text_gradient_update_span */
    union {
        u8  gradient_mode;                  /* 0x0C non-zero: gradient quads (text_set_gradient_mode) */
        u32 gradient_flags;                 /* the whole word: bit 0 = horizontal ramp (stops 0-3), bit 1 = vertical ramp
                                               (stops 4-5), bit 2 = one colour per glyph (sampled at its centre) */
    };
    TextGradientStop gradient_stops[6];     /* 0x10 text_draw copies all 6; text_gradient_update_stops uses the first 4 */
    union {
        u32 color;                          /* 0x58 default colour word (RGBA), used when color_index == 0x12 */
        f32 color_f32;                      /* the same word: the original copies it through f32 registers */
    };
    s32 area_x;                             /* 0x5C draw-area origin in pixels, init 0 */
    s32 area_y;                             /* 0x60 init 0 */
    s32 area_width;                         /* 0x64 draw-area size in pixels, init 512 */
    s32 area_height;                        /* 0x68 init 448 */
    f32 x;                                  /* 0x6C */
    f32 y;                                  /* 0x70 */
    f32 advance_scale;                      /* 0x74 text_set_advance_scale */
    f32 scale_x;                            /* 0x78 text_set_scale_xy */
    f32 scale_y;                            /* 0x7C text_set_scale_xy (line-height scale) */
    f32 unk_80;                             /* 0x80 init 1.0 */
    f32 aspect;                             /* 0x84 init 0.5: vertical factor (half-height field output) */
    f32 box_x;                              /* 0x88 text_set_box */
    f32 box_y;                              /* 0x8C */
    f32 box_width;                          /* 0x90 */
    f32 box_height;                         /* 0x94 */
    u32 flags;                              /* 0x98 text_set_flags */
    u32 font_slot;                          /* 0x9C text_set_font */
    s8  color_index;                        /* 0xA0 0x12 = default colour */
    u8  wrap_enabled;                       /* 0xA1 text_set_wrap_enabled */
    s8  fixed_advance;                      /* 0xA2 non-zero: use fixed_advance_width for every glyph */
    u8  _unk_A3;                            /* 0xA3 */
    f32 fixed_advance_width;                /* 0xA4 */
    f32 rotation;                           /* 0xA8 */
    f32 custom_align_x;                     /* 0xAC horizontal alignment fraction used with flag 4 */
    f32 custom_align_y;                     /* 0xB0 vertical alignment fraction used with flag 0x400 */
    s8  shadow_color;                       /* 0xB4 */
    u8  _unk_B5[3];                         /* 0xB5 */
    union {
        u32 shadow_color_word;              /* 0xB8 colour word the shadow pass puts in `color` */
        f32 shadow_color_f32;               /* the same word, copied through f32 registers */
    };
    f32 shadow_dx;                          /* 0xBC */
    f32 shadow_dy;                          /* 0xC0 */
    char text[0x100];                       /* 0xC4 */
} TextState;                                /* 0x1C4 */

/* Strings queued for one font by text_draw in queued mode; flushed by text_flush_queued. */
typedef struct TextQueue {
    TextState entries[TEXT_QUEUE_ENTRIES];  /* 0x00 */
    u32 count;                              /* 0x1C400 */
} TextQueue;                                /* 0x1C404 */

/*
 * Glyph descriptor, 0x28 bytes, built by text_font_create from an 11-byte record of the font file.
 * Sizes are in screen units: x / 512, y / 448.
 */
typedef struct TextGlyph {
    f32 width;                              /* 0x00 raw[2] / 512 */
    f32 height;                             /* 0x04 raw[3] / 448 */
    u32 uv[4];                              /* 0x08 GS UV words for the four corners, (u << 4) | (v << 20) */
    f32 advance;                            /* 0x18 raw[8] (signed) / 512 */
    f32 x_offset;                           /* 0x1C raw[9] (signed) / 512 */
    f32 y_offset;                           /* 0x20 raw[10] (signed) / 448 */
    u8 *raw;                                /* 0x24 the 16-byte record this glyph came from */
} TextGlyph;                                /* 0x28 */

/*
 * Font object (text_font_create). The first 0x186A0 bytes double as packet storage when text_batch_begin gets no
 * buffer; the glyph records and descriptors (num_items each) follow the 0x18B00-byte fixed part in the same allocation.
 * The tex_* words are the pieces of the GS TEX0 register text_batch_begin assembles.
 */
typedef struct TextFont {
    u8        packet_area[0x186A0];         /* 0x00000 */
    f32       line_height;                  /* 0x186A0 font header +0x13 (signed) / 448 */
    u32       gs_flags;                     /* 0x186A4 0 or 0x80 (font header bit 0): PRMODE AA bit, OR-ed with 0x158 */
    u8       *gif_nloop;                    /* 0x186A8 GIF tag whose NLOOP text_batch_end patches */
    u32      *packet_header;                /* 0x186AC start of the packet (VIF words) */
    TextGlyph *glyphs[256];                 /* 0x186B0 indexed by character code, NULL = no glyph */
    u8       *raw_records;                  /* 0x18AB0 num_items x 16 bytes */
    TextGlyph *glyph_table;                 /* 0x18AB4 num_items descriptors */
    u8       *packet_base;                  /* 0x18AB8 */
    u8       *packet_cursor;                /* 0x18ABC next free byte of the packet */
    struct {
        u32 unk_00;
        s16 width;                          /* 0x18AC4 texture width in pixels */
        s16 height;                         /* 0x18AC6 texture height */
        u32 unk_08;
        u32 unk_0C;
    } tex;                                  /* 0x18AC0 copy of the font file's 16-byte texture header */
    u32       vram_handle;                  /* 0x18AD0 gs_vram_alloc_texture result (TBP0 | allocator << 16) */
    s32       tex_psm;                      /* 0x18AD4 0x24 (PSMT4HL) or 0x2C (PSMT4HH), by allocator index */
    s32       tex_tbw;                      /* 0x18AD8 texture buffer width in 64-pixel units */
    s32       tex_tw;                       /* 0x18ADC log2 of the width, rounded up */
    s32       tex_th;                       /* 0x18AE0 log2 of the height, rounded up */
    s32       palette_index;                /* 0x18AE4 0..2, from font header bits 1-2 */
    s32       clut_block;                   /* 0x18AE8 palette_lut[palette_index] (TEX0 CBP) */
    s32       batch_count;                  /* 0x18AEC items added to the open batch; 0 = empty */
    u8       *comp_buffer;                  /* 0x18AF0 compressed texture data kept by text_font_create, or NULL */
    u8        batch_mode;                   /* 0x18AF4 0 = sprites, 1 = triangle strips */
    u8        _unk_18AF5[0x0B];             /* 0x18AF5 */
} TextFont;                                 /* 0x18B00 */

typedef struct TextManager {
    u32  palette[3];                        /* 0x00 handles set up by func_00128F30, indexed by text_font_create */
    u8  *fonts[TEXT_FONT_SLOTS];            /* 0x0C font objects (text_load_font / text_load_default_font) */
    TextQueue *queues;                      /* 0x34 pool of TEXT_FONT_SLOTS TextQueue groups */
    u32  unk_38;                            /* 0x38 */
    TextState state;                        /* 0x3C the live draw state */
    u8   immediate_mode;                    /* 0x200 0 = queue (default), 1 = draw now (text_set_immediate_mode) */
} TextManager;

/*
 * Byte offset of fonts[] inside the manager. Some functions index it with explicit pointer math instead of
 * `mgr->fonts[i]`: for a variable index GCC splits the 0xC base differently (`(i + 2) << 2` plus a 4 displacement)
 * and the object no longer matches the original, so those spots are written as base + TEXT_FONTS_OFFSET.
 */
#define TEXT_FONTS_OFFSET __builtin_offsetof(TextManager, fonts)

/* Byte inside a font object (the font struct is not modelled yet) that text_flush_queued clears after a font's batch is submitted. */
#define TEXT_FONT_BATCH_STATE 0x18AF4

#define TEXT_ASSERT_OFFSET(type, field, off) \
    _Static_assert(__builtin_offsetof(type, field) == (off), #type "." #field " is not at " #off)

_Static_assert(sizeof(u8 *) == 4, "TextManager assumes 32-bit pointers");
_Static_assert(sizeof(TextGradientStop) == 0x0C, "TextGradientStop size");
TEXT_ASSERT_OFFSET(TextGradientStop, rgba, 0x04);
_Static_assert(sizeof(TextState) == 0x1C4, "TextState size");
TEXT_ASSERT_OFFSET(TextState, gradient_mode, 0x0C);
TEXT_ASSERT_OFFSET(TextState, gradient_start, 0x00);
TEXT_ASSERT_OFFSET(TextState, gradient_inv_span, 0x08);
TEXT_ASSERT_OFFSET(TextState, gradient_stops, 0x10);
TEXT_ASSERT_OFFSET(TextState, color, 0x58);
TEXT_ASSERT_OFFSET(TextState, area_x, 0x5C);
TEXT_ASSERT_OFFSET(TextState, area_y, 0x60);
TEXT_ASSERT_OFFSET(TextState, area_width, 0x64);
TEXT_ASSERT_OFFSET(TextState, area_height, 0x68);
TEXT_ASSERT_OFFSET(TextState, x, 0x6C);
TEXT_ASSERT_OFFSET(TextState, y, 0x70);
TEXT_ASSERT_OFFSET(TextState, advance_scale, 0x74);
TEXT_ASSERT_OFFSET(TextState, scale_x, 0x78);
TEXT_ASSERT_OFFSET(TextState, scale_y, 0x7C);
TEXT_ASSERT_OFFSET(TextState, aspect, 0x84);
TEXT_ASSERT_OFFSET(TextState, box_x, 0x88);
TEXT_ASSERT_OFFSET(TextState, box_height, 0x94);
TEXT_ASSERT_OFFSET(TextState, flags, 0x98);
TEXT_ASSERT_OFFSET(TextState, font_slot, 0x9C);
TEXT_ASSERT_OFFSET(TextState, color_index, 0xA0);
TEXT_ASSERT_OFFSET(TextState, wrap_enabled, 0xA1);
TEXT_ASSERT_OFFSET(TextState, fixed_advance, 0xA2);
TEXT_ASSERT_OFFSET(TextState, fixed_advance_width, 0xA4);
TEXT_ASSERT_OFFSET(TextState, rotation, 0xA8);
TEXT_ASSERT_OFFSET(TextState, custom_align_x, 0xAC);
TEXT_ASSERT_OFFSET(TextState, custom_align_y, 0xB0);
TEXT_ASSERT_OFFSET(TextState, shadow_color, 0xB4);
TEXT_ASSERT_OFFSET(TextState, shadow_color_word, 0xB8);
TEXT_ASSERT_OFFSET(TextState, shadow_dx, 0xBC);
TEXT_ASSERT_OFFSET(TextState, shadow_dy, 0xC0);
TEXT_ASSERT_OFFSET(TextState, text, 0xC4);
_Static_assert(sizeof(TextQueue) == 0x1C404, "TextQueue size (also the pool stride)");
TEXT_ASSERT_OFFSET(TextQueue, count, 0x1C400);
_Static_assert(sizeof(TextGlyph) == 0x28, "TextGlyph size");
TEXT_ASSERT_OFFSET(TextGlyph, uv, 0x08);
TEXT_ASSERT_OFFSET(TextGlyph, advance, 0x18);
TEXT_ASSERT_OFFSET(TextGlyph, x_offset, 0x1C);
TEXT_ASSERT_OFFSET(TextGlyph, y_offset, 0x20);
TEXT_ASSERT_OFFSET(TextGlyph, raw, 0x24);
_Static_assert(sizeof(TextFont) == 0x18B00, "TextFont size");
TEXT_ASSERT_OFFSET(TextFont, line_height, 0x186A0);
TEXT_ASSERT_OFFSET(TextFont, gs_flags, 0x186A4);
TEXT_ASSERT_OFFSET(TextFont, gif_nloop, 0x186A8);
TEXT_ASSERT_OFFSET(TextFont, packet_header, 0x186AC);
TEXT_ASSERT_OFFSET(TextFont, glyphs, 0x186B0);
TEXT_ASSERT_OFFSET(TextFont, raw_records, 0x18AB0);
TEXT_ASSERT_OFFSET(TextFont, glyph_table, 0x18AB4);
TEXT_ASSERT_OFFSET(TextFont, packet_base, 0x18AB8);
TEXT_ASSERT_OFFSET(TextFont, packet_cursor, 0x18ABC);
TEXT_ASSERT_OFFSET(TextFont, tex, 0x18AC0);
_Static_assert(__builtin_offsetof(TextFont, tex.width) == 0x18AC4, "TextFont.tex.width");
_Static_assert(__builtin_offsetof(TextFont, tex.height) == 0x18AC6, "TextFont.tex.height");
TEXT_ASSERT_OFFSET(TextFont, vram_handle, 0x18AD0);
TEXT_ASSERT_OFFSET(TextFont, tex_psm, 0x18AD4);
TEXT_ASSERT_OFFSET(TextFont, tex_tbw, 0x18AD8);
TEXT_ASSERT_OFFSET(TextFont, tex_tw, 0x18ADC);
TEXT_ASSERT_OFFSET(TextFont, tex_th, 0x18AE0);
TEXT_ASSERT_OFFSET(TextFont, palette_index, 0x18AE4);
TEXT_ASSERT_OFFSET(TextFont, clut_block, 0x18AE8);
TEXT_ASSERT_OFFSET(TextFont, batch_count, 0x18AEC);
TEXT_ASSERT_OFFSET(TextFont, comp_buffer, 0x18AF0);
TEXT_ASSERT_OFFSET(TextFont, batch_mode, 0x18AF4);
TEXT_ASSERT_OFFSET(TextManager, fonts, 0x0C);
TEXT_ASSERT_OFFSET(TextManager, queues, 0x34);
TEXT_ASSERT_OFFSET(TextManager, state, 0x3C);
TEXT_ASSERT_OFFSET(TextManager, immediate_mode, 0x200);

#endif /* READABLE_TEXT_H */
