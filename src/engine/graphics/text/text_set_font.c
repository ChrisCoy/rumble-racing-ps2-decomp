/* @orig func_0012B370 0x0012B370 */
#include "ps2types.h"
#include "engine/graphics/text.h"

extern TextManager *g_text_manager;

/**
 * text_set_font - select the font slot used by following text_draw / text_get_width calls.
 * Stored in the draw state (manager + 0xD8). It indexes both the manager's fonts[10] and the per-font queue
 * group, so the slot must have been filled by text_load_font or text_load_default_font.
 * @orig func_0012B370
 */
void text_set_font(u32 slot)
{
    g_text_manager->state.font_slot = slot;
}
