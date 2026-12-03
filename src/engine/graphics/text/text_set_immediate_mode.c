/* @orig func_0012B380 0x0012B380 */
#include "ps2types.h"
#include "engine/graphics/text.h"

extern TextManager *g_text_manager;

/**
 * text_set_immediate_mode - choose how text_draw behaves (byte at manager + 0x200).
 * 0 = queue the string for text_flush_queued (default, set by text_manager_init);
 * 1 = render it right away. Callers read the old value with text_get_immediate_mode and restore it afterwards.
 * @orig func_0012B380
 */
void text_set_immediate_mode(u8 immediate)
{
    g_text_manager->immediate_mode = immediate;
}
