/* @orig func_001CC180 0x001CC180 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void text_set_font(u32 value);
extern void *heap_alloc(u32 size, u32 alignment, u32 flags);
extern void util_mem_set(void *dst, s32 val, u32 size);
extern void heap_free(void *ptr);
extern void gfx_plate_tint_palette(void *src, void *dst, void *info);
extern void gfx_plate_upload_clut(s32 id, void *buf);
extern void gfx_plate_upload_pixels(s32 id, void *buf);
extern void gfx_plate_blit_string(s32 param2, s32 val4, s16 val1, s16 val2, void *buf5, s32 val80, s32 val20);

/*
 * Global variables
 */
extern u8 *g_text_manager;
extern u8 *D_001EDAA0;

/*
 * func_001CC180
 *
 * Allocates temporary memory buffers, initializes them, performs texture / sprite
 * or sound data generation/processing for the specified entity, transfers the data,
 * and frees the temporary buffers.
 */
void gfx_plate_render_text(s32 id, s32 param2)
{
    u8 *base;
    s32 index;
    u8 *info;
    s16 val1;
    s16 val2;
    s32 val4;
    s32 offsetMultiplier;
    void *buf1;
    void *buf2;
    u8 *srcData;

    text_set_font(4);

    base = g_text_manager;
    index = *(s32 *)(base + 0xD8);
    info = *(u8 **)(base + index * 4 + 0xC);

    val1 = *(s16 *)(info + 0x18AC4);
    val2 = *(s16 *)(info + 0x18AC6);
    val4 = *(s32 *)(info + 0x18AF0);
    offsetMultiplier = *(s32 *)(info + 0x18AE4);

    buf1 = heap_alloc(0x800, 1, 0x10);
    util_mem_set(buf1, 0, 0x800);

    buf2 = heap_alloc(0x40, 1, 0x10);

    gfx_plate_blit_string(param2, val4, val1, val2, buf1, 0x80, 0x20);

    srcData = (u8 *)0x001E9980 + offsetMultiplier * 0x40;
    gfx_plate_tint_palette(srcData, buf2, D_001EDAA0 + id * 0x30 + 0x20);

    gfx_plate_upload_pixels(id, buf1);
    gfx_plate_upload_clut(id, buf2);

    heap_free(buf2);
    heap_free(buf1);
}
