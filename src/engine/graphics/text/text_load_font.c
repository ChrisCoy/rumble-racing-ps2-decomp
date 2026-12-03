/* @orig func_0012B2F0 0x0012B2F0 */
#include "ps2types.h"
#include "engine/graphics/text.h"

extern u32 text_font_create(void *font_data, void *table, s32 has_compressed_data); /* func_00128800 */

/**
 * text_load_font - build a font from loaded font data (optionally compressed) and store it in slot `index` of
 * the manager's fonts[10] (manager = gp[-0x7C40], fonts at +0x0C). Called by RR_HandleSfn, the 'Sfn' chunk handler.
 * @orig func_0012B2F0
 */
void text_load_font(s32 index, void *font_data, s32 has_compressed_data) {
    u32 result = text_font_create(font_data, (void *)GP32(-0x7c40), has_compressed_data);
    /* pointer math kept on purpose: `fonts[index]` on the struct does not match (see TEXT_FONTS_OFFSET) */
    ((u32 *)(GP32(-0x7c40) + TEXT_FONTS_OFFSET))[index] = result;
}
