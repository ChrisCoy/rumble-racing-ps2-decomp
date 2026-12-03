/* @orig func_00129020 0x00129020 */
#include "ps2types.h"
#include "engine/graphics/text.h"

extern void heap_free(u32 arg0); /* func_00121230 */

/**
 * text_font_free_comp_buffer - heap_free the buffer text_font_create keeps in font->comp_buffer (the compressed
 * texture data) and clear it; nothing happens when it is already NULL. Callers: text_font_destroy, 001CC0E0.
 * @orig func_00129020
 */
void text_font_free_comp_buffer(TextFont *font) {
    u32 *field = (u32 *)&font->comp_buffer;
    u32 val = *field;
    if (val != 0) {
        heap_free(val);
        *field = 0;
    }
}
