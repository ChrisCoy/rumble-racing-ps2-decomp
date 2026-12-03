/* @orig func_001290F0 0x001290F0 */
#include "ps2types.h"
#include "engine/graphics/text.h"

/* GS registers addressed by the A+D block (the second quadword of each entry). */
enum {
    GS_REG_TEX0_1 = 0x06,
    GS_REG_TEX1_1 = 0x14,
    GS_REG_PRMODE = 0x1B,
    GS_REG_TEXA = 0x3B,
    GS_REG_ALPHA_1 = 0x42
};

/**
 * text_batch_begin - start a font's GS packet in `buf` (the font object's own packet_area when buf is NULL).
 * Packet: +0x00/+0x04 VIF NOPs, +0x08 FLUSHA, +0x0C DIRECT (count patched by text_batch_end), then a GIF tag at +0x10
 * (PRE, NLOOP 5, A+D; PRIM = sprite in mode 0, triangle strip in mode 1) followed by five A+D writes:
 *     TEX0_1 (from the font's tex_* fields and the CLUT block), TEX1_1 = 0x60 (linear mag/min), ALPHA_1 = 0x44
 *     (Cs*As + Cd*(1-As)), TEXA = 0xFF00008000 (TA0 0x80, TA1 0xFF), PRMODE = flags (IIP|TME|ABE|FST, plus AA from
 *     the font header; mode 1 clears AA)
 * and a second GIF tag at +0x70 (REGS RGBAQ, UV, XYZF2, UV, XYZF2 = 5 registers per loop in mode 0, 12 per loop in
 * mode 1) whose NLOOP text_batch_end patches with the item count. The write cursor ends at +0x80.
 * Callers: text_draw (immediate mode) and text_flush_queued; each ends with text_batch_end and gs_ot_add_copy.
 * @orig func_001290F0
 */
void text_batch_begin(TextFont *font, u8 *buf) {
    u8 *p;
    u32 flags;
    u8 mode;
    u64 val;

    if (buf != NULL) {
        font->packet_base = buf;
    } else {
        font->packet_base = (u8 *)font;
    }
    p = font->packet_base;
    font->packet_cursor = p;
    font->batch_count = 0;
    font->packet_header = (u32 *)p;

    *(u32 *)(p + 0x00) = 0;          /* VIF NOP */
    *(u32 *)(p + 0x04) = 0;          /* VIF NOP */
    *(u32 *)(p + 0x08) = 0x13000000; /* VIF FLUSHA */
    *(u32 *)(p + 0x0c) = 0;          /* VIF DIRECT, count filled in by text_batch_end */

    mode = font->batch_mode;
    flags = font->gs_flags | 0x158;  /* PRMODE: IIP | TME | ABE | FST */
    if (mode == 1) {
        flags &= ~0x80;   /* AA off; the masked value is also stored at +0x60 */
        *(u64 *)(p + 0x10) = ((u64)(s64)(s32)(flags | 0x04) << 47) | 0x1000400000000005ULL;
    } else if (mode == 0) {
        *(u64 *)(p + 0x10) = ((u64)(s64)(s32)(flags | 0x06) << 47) | 0x1000400000000005ULL;
    }
    *(u64 *)(p + 0x18) = 0x0e;       /* GIF REGS: A+D */

    val = ((u64)(s64)(s32)(font->vram_handle & ~0x30000))
        | ((u64)(s64)(s32)font->tex_tbw << 14)
        | ((u64)(s64)(s32)font->tex_psm << 20)
        | ((u64)(s64)(s32)font->tex_tw << 26)
        | ((u64)(s64)(s32)font->tex_th << 30)
        | (4ULL << 32)
        | ((u64)(s64)(s32)font->clut_block << 37)
        | (0x2000ULL << 48);
    *(u64 *)(p + 0x20) = val;
    *(u64 *)(p + 0x28) = GS_REG_TEX0_1;
    *(u64 *)(p + 0x30) = 0x60;
    *(u64 *)(p + 0x38) = GS_REG_TEX1_1;
    *(u64 *)(p + 0x40) = 0x44;
    *(u64 *)(p + 0x48) = GS_REG_ALPHA_1;
    *(u64 *)(p + 0x50) = 0xff00008000ULL;
    *(u64 *)(p + 0x58) = GS_REG_TEXA;
    *(u64 *)(p + 0x60) = (u64)(s64)(s32)flags;
    *(u64 *)(p + 0x68) = GS_REG_PRMODE;

    font->gif_nloop = p + 0x70;
    if (mode == 1) {
        *(u64 *)(p + 0x70) = 0xc400000000008000ULL;
        *(u64 *)(p + 0x78) = 0x431431c31c31ULL;
    } else if (mode == 0) {
        *(u64 *)(p + 0x70) = 0x5400000000008000ULL;
        *(u64 *)(p + 0x78) = 0x43431ULL;
    }
    font->packet_cursor = p + 0x80;
}
