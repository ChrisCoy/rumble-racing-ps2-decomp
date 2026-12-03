/* @orig func_00128800 0x00128800 */
#include "ps2types.h"
#include "engine/graphics/text.h"

extern void *heap_alloc(u32 size, u32 align, u32 flags); /* func_00120E60 */
extern void util_mem_copy(void *dst, const void *src, u32 size); /* func_00120330 */
extern u32  gs_vram_alloc_texture(s16 w, s16 h); /* func_0012AEA0 */
extern void sceGsSetDefLoadImage(void *sp_ctx, s32 mode, s16 param3, s16 param4, s32 zero1, s32 zero2, s16 w, s16 h);
extern void FlushCache(s32 mode);
extern void sceGsExecLoadImage(void *sp_ctx, u32 offset);
extern s32 sceGsSyncPath(s32 mode);

/**
 * text_font_create - build a font object from a font file image.
 * File header (`header`): +0x0A u16 glyph count, +0x0C flags (bit 0: antialias, bits 1-2: palette 0/1/2), +0x13
 * signed line height (/ 448), +0x14 offset of the glyph records (11 bytes each: char code u16, w, h, u u16, v u16,
 * advance, x offset, y offset), +0x1C offset of the texture (16-byte header, then pixels).
 * One heap_alloc holds the 0x18B00-byte TextFont, the 16-byte raw records and the 0x28-byte TextGlyph descriptors.
 * The glyph table is indexed by character code. The texture is uploaded to GS memory from gs_vram_alloc_texture
 * (sceGsSetDefLoadImage / ExecLoadImage; with `has_compressed_data` a copy of the pixels is also kept in
 * comp_buffer). tex_tbw / tex_tw / tex_th / tex_psm are the TEX0 pieces text_batch_begin assembles later.
 * `palette_lut` is the text manager's palette[3]; clut_block = palette_lut[palette_index].
 * Callers: text_load_font, text_load_default_font.
 * @orig func_00128800
 */
void *text_font_create(u8 *header, u32 *palette_lut, s32 has_compressed_data) {
    u16 num_items = *(u16 *)(header + 0xa);
    u32 alloc_size = (u32)num_items * 0x10 + sizeof(TextFont) + ((u32)num_items * 4 + (u32)num_items) * 8;
    TextFont *font = (TextFont *)heap_alloc(alloc_size, 2, 0x10);

    font->raw_records = (u8 *)font + sizeof(TextFont);
    font->glyph_table = (TextGlyph *)((u8 *)font + sizeof(TextFont) + (u32)num_items * 0x10);
    font->batch_mode = 0;

    /* The glyph table is written as base + offset arithmetic on purpose: with `font->glyphs[i]` GCC knows the stores cannot touch
       raw_records / glyph_table and keeps them in registers, the original reloads them (not matching). */
    for (s32 i = 0; i < 0x100; i++) {
        *(u32 *)((u8 *)font + __builtin_offsetof(TextFont, glyphs) + i * 4) = 0;
    }

    u32 flag_bits = *(u32 *)(header + 0xc) & 6;
    s32 pal_idx = 0;
    if (flag_bits == 4) {
        pal_idx = 1;
    } else if (flag_bits == 2) {
        pal_idx = 2;
    }

    font->palette_index = pal_idx;
    font->clut_block = palette_lut[pal_idx];

    u8 *src_data = header + *(s32 *)(header + 0x14);
    u8 *item_raw = font->raw_records;
    TextGlyph *item_desc = font->glyph_table;

    for (s32 i = 0; i < (s32)(u32)num_items; i++) {
        u8 *dst = item_raw + i * 0x10;
        u8 *src = src_data; /* copy uses a temp; the record stride is 0xB bytes */
        for (s32 j = 8; j > 0; j--) {
            dst[0] = src[0];
            dst[1] = src[1];
            dst += 2;
            src += 2;
        }

        u8 *cur = item_raw + i * 0x10;
        src_data += 0xb;
        u32 lut_key = (u32)cur[0] | ((u32)cur[1] << 8);
        *(TextGlyph **)((u8 *)font + __builtin_offsetof(TextFont, glyphs) + lut_key * 4) = item_desc + i;
    }

    u32 data_offset = *(u32 *)(header + 0x1c);
    u8 *data_ptr = header + data_offset;
    util_mem_copy(&font->tex, data_ptr, 0x10);
    data_ptr += 0x10;

    if (has_compressed_data == 0) {
        font->comp_buffer = NULL;
    } else {
        s16 w = font->tex.width;
        s16 h = font->tex.height;
        s32 prod = (s32)w * (s32)h;
        if (prod < 0) {
            prod++;
        }
        s32 comp_size = prod >> 1;
        void *comp_buf = heap_alloc((u32)comp_size, 1, 0x10);
        font->comp_buffer = comp_buf;
        util_mem_copy(comp_buf, data_ptr, (u32)comp_size);
    }

    s16 dim_w = font->tex.width;
    s16 dim_h = font->tex.height;
    u32 mode = gs_vram_alloc_texture(dim_w, dim_h);
    font->vram_handle = mode;

    u32 param4 = 0x2c;
    if (((mode >> 16) & 3) == 0) {
        param4 = 0x24;
    }
    font->tex_psm = param4;

    s32 w_adj = dim_w + 0x3f;
    if (w_adj < 0) {
        w_adj += 0x3f;
    }
    font->tex_tbw = w_adj >> 6;

    u32 lz_w = ps2_plzcw(dim_w);
    u32 shift_w = 0x1e - lz_w;
    if (dim_w != (1 << (shift_w & 0x1f))) {
        shift_w++;
    }
    font->tex_tw = shift_w;

    u32 lz_h = ps2_plzcw(dim_h);
    u32 shift_h = 0x1e - lz_h;
    if (dim_h != (1 << (shift_h & 0x1f))) {
        shift_h++;
    }
    font->tex_th = shift_h;

    for (s32 i = 0; i < (s32)(u32)num_items; i++) {
        TextGlyph *desc = item_desc + i;
        u8 *raw = item_raw + i * 0x10;

        desc->raw = raw;

        u32 b4 = raw[4];
        u32 b5 = raw[5];
        u32 b2 = raw[2];
        u32 b6 = raw[6];
        u32 b7 = raw[7];
        u32 b3 = raw[3];

        u32 t2 = b4 | (b5 << 8);
        u32 t3 = t2 + b2;
        u32 a2_val = b6 | (b7 << 8);
        u32 a1_val = a2_val + b3;

        desc->uv[0] = (t2 << 4) + (a2_val << 20);
        desc->uv[1] = (t3 << 4) + (a2_val << 20);
        desc->uv[2] = (t2 << 4) + (a1_val << 20);
        desc->uv[3] = (t3 << 4) + (a1_val << 20);

        desc->advance = (f32)(s8)raw[8] / 512.0f;
        desc->x_offset = (f32)(s8)raw[9] / 512.0f;
        desc->y_offset = (f32)(s8)raw[10] / 448.0f;

        desc->width = (f32)raw[2] / 512.0f;
        desc->height = (f32)raw[3] / 448.0f;
    }

    font->line_height = (f32)(s8)header[0x13] / 448.0f;

    u32 flag1 = 0;
    if ((*(u32 *)(header + 0xc) & 1) != 0) {
        flag1 = 0x80;
    }
    font->gs_flags = flag1;

    u8 stack_ctx[0x60] __attribute__((aligned(16)));
    sceGsSetDefLoadImage(
        stack_ctx,
        (s32)(s16)mode,
        *(s16 *)&font->tex_tbw,
        *(s16 *)&font->tex_psm,
        0,
        0,
        font->tex.width,
        font->tex.height
    );

    FlushCache(0);
    sceGsExecLoadImage(stack_ctx, (u32)(uintptr_t)data_ptr);
    sceGsSyncPath(0);

    return font;
}
