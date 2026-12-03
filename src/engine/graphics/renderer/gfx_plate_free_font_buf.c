#include "ps2types.h"

extern void text_set_font(u32 font_slot);          /* func_0012B370 */
extern void text_font_free_comp_buffer(u32 font);  /* func_00129020 */

/* Text manager pointer (-0x7c40($gp), D_001E9AB0). */
extern u8 *g_text_manager;

/*
 * gfx_plate_free_font_buf (@orig func_001CC0E0)
 *
 * Selects font slot 4 (license plate font) and frees its decompressed
 * temporary glyph buffer.
 */
void gfx_plate_free_font_buf(void)
{
    u8 *mgr;
    s32 slot;

    text_set_font(4);
    mgr = g_text_manager;
    slot = *(s32 *)(mgr + 0xD8);
    text_font_free_comp_buffer(*(u32 *)(mgr + slot * 4 + 0xC));
}
