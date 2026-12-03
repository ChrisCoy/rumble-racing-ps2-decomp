/* @orig func_00129070 0x00129070 */
#include "ps2types.h"
#include "engine/graphics/text.h"

extern void gs_vram_free(u32 a0, u32 a1); /* func_0012AAF0 */
extern void text_font_free_comp_buffer(TextFont *font); /* func_00129020 */
extern void heap_free(u32 a0); /* func_00121230 */

/**
 * text_font_destroy - release a font made by text_font_create (`obj` is the font's address as an integer: the field
 * offset is added to a u32 because a typed pointer reorders the add and no longer matches): its GS texture memory (the allocator index sits in bits
 * 16-17 of vram_handle, allocators at 0x1FD0B0 + index * 0x414), the compressed-data buffer and the object itself.
 * Callers: text_font_unload, text_manager_shutdown.
 * @orig func_00129070
 */
void text_font_destroy(u32 obj)
{
    u32 val = *(u32 *)(obj + __builtin_offsetof(TextFont, vram_handle));
    u32 index = (val >> 16) & 3;
    gs_vram_free(0x1FD0B0 + index * 0x414, val & 0xFFFCFFFF);
    text_font_free_comp_buffer((TextFont *)obj);
    heap_free(obj);
}
