/* @orig func_0012B8E0 0x0012B8E0 */
#include "ps2types.h"
#include "engine/graphics/text.h"

extern TextManager *g_text_manager;

/**
 * text_set_wrap_enabled - draw-state byte at manager + 0xDD. When set (and the string argument is NULL)
 * text_render_string lays the text out through text_layout_wrapped inside the box from text_set_box;
 * text_draw copies the box into a queued entry only when this is set.
 * @orig func_0012B8E0
 */
void text_set_wrap_enabled(u8 enabled)
{
    g_text_manager->state.wrap_enabled = enabled;
}
