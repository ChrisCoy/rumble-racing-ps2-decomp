/* @orig func_0012B140 0x0012B140 */
#include "ps2types.h"
#include "engine/graphics/text.h"

/**
 * text_load_default_font - build a font from the header embedded at 0x001DC7C0 (uncompressed) and store it
 * in slot `index` of the manager's fonts[10]. The init path uses slot 0.
 * @orig func_0012B140
 */

extern u32 text_font_create(u32 arg0, void *arg1, s32 arg2);
extern TextManager *g_text_manager;

void text_load_default_font(s32 index)
{
    u32 result;

    result = text_font_create(0x001DC7C0, g_text_manager, 0);
    /* pointer math kept on purpose: `fonts[index]` on the struct does not match (see TEXT_FONTS_OFFSET) */
    ((u8 **)((u8 *)g_text_manager + TEXT_FONTS_OFFSET))[index] = (u8 *)result;
}
