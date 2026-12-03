/* @orig func_001CBC90 0x001CBC90 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void gfx_blit_4bpp_rect(void *params);

/*
 * Global font/graphics context pointer accessed via gp-relative addressing.
 */
extern void *g_text_manager; /* gp-relative base object */

struct GlyphInfo {
    u8 pad0[2];
    u8 width;       /* 0x02 */
    u8 height;      /* 0x03 */
    u8 u_lo;        /* 0x04 */
    u8 u_hi;        /* 0x05 */
    u8 v_lo;        /* 0x06 */
    u8 v_hi;        /* 0x07 */
    s8 advance_x;   /* 0x08 */
    s8 offset_x;    /* 0x09 */
    s8 offset_y;    /* 0x0A */
};

struct GlyphNode {
    u8 pad[0x24];
    struct GlyphInfo *info; /* 0x24 */
};

struct RenderParams {
    u32 arg1;       /* 0x50 */
    u32 arg2;       /* 0x54 */
    u32 arg3;       /* 0x58 */
    u32 arg4;       /* 0x5C */
    s32 total_w;    /* 0x60 */
    s32 total_h;    /* 0x64 */
    u32 u_coord;    /* 0x68 */
    u32 v_coord;    /* 0x6C */
    u32 width;      /* 0x70 */
    u32 height;     /* 0x74 */
    s32 posX;       /* 0x78 */
    s32 posY;       /* 0x7C */
};

/*
 * func_001CBC90
 * Measures string bounds, calculates centered/aligned offsets within a box (box_w, box_h),
 * and renders each character glyph via func_001CBB00.
 */
void gfx_plate_blit_string(const char *str, u32 p1, u32 p2, u32 p3, u32 p4, s32 box_w, s32 box_h) {
    u8 **table;
    struct GlyphNode *node;
    struct GlyphInfo *glyph;
    const char *s;
    s32 min_y;
    s32 max_y;
    s32 total_advance;
    s32 start_x;
    s32 start_y;
    struct RenderParams params;

    /*
     * Look up glyph table from gp object:
     * offset 0xd8 gives an index/offset, scaled by 4, added to base + 0xc, then + 0x186b0.
     */
    u8 *gp_obj = (u8 *)g_text_manager;
    s32 idx = *(s32 *)(gp_obj + 0xD8);
    table = (u8 **)(*(u8 **)(gp_obj + (idx * 4) + 0xC) + 0x186B0);

    node = (struct GlyphNode *)table[(u8)str[0]];
    glyph = node ? node->info : NULL;

    min_y = (s8)glyph->offset_y;
    max_y = (s8)glyph->offset_y + (u8)glyph->height;
    total_advance = 0;

    for (s = str; *s != '\0'; s++) {
        u8 c = (u8)*s;
        if (c >= 'a' && c <= 'z') {
            c -= 0x20;
        }

        node = (struct GlyphNode *)table[c];
        glyph = node ? node->info : NULL;

        total_advance += (s8)glyph->advance_x;
        if ((s8)glyph->offset_y < min_y) {
            min_y = (s8)glyph->offset_y;
        }

        if (max_y < (s8)glyph->offset_y + (u8)glyph->height) {
            max_y = (s8)glyph->offset_y + (u8)glyph->height;
        }
    }

    start_x = box_w - (total_advance + (s8)glyph->offset_x + 1);
    if (start_x < 0) {
        start_x++;
    }
    start_x >>= 1;

    start_y = box_h - ((max_y - min_y) + 1);
    if (start_y < 0) {
        start_y++;
    }
    start_y = (start_y >> 1) - min_y;

    params.arg1 = p1;
    params.arg2 = p2;
    params.arg3 = p3;
    params.arg4 = p4;
    params.total_w = box_w;
    params.total_h = box_h;

    for (s = str; *s != '\0'; s++) {
        u8 c = (u8)*s;
        if (c >= 'a' && c <= 'z') {
            c -= 0x20;
        }

        node = (struct GlyphNode *)table[c];
        glyph = node ? node->info : NULL;

        params.u_coord = (glyph->u_hi << 8) | glyph->u_lo;
        params.v_coord = (glyph->v_hi << 8) | glyph->v_lo;
        params.width = glyph->width;
        params.height = glyph->height;
        params.posX = start_x + (s8)glyph->offset_x;
        params.posY = start_y + (s8)glyph->offset_y;

        gfx_blit_4bpp_rect(&params);

        start_x += (s8)glyph->advance_x;
    }
}
