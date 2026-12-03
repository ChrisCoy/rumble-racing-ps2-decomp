/* @orig func_0012B8F0 0x0012B8F0 */
#include "ps2types.h"
#include "engine/graphics/text.h"

extern TextManager *g_text_manager;

/**
 * text_set_flags - draw-state flags (manager + 0xD4). Bits read by text_render_string: 0x10000 = drop shadow,
 * 1/2/4 = horizontal alignment, 0x100/0x200/0x400 = vertical alignment.
 * @orig func_0012B8F0
 */
void text_set_flags(u32 flags)
{
    g_text_manager->state.flags = flags;
}
