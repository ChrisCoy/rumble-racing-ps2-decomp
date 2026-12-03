/* @orig func_0012B390 0x0012B390 */
#include "ps2types.h"
#include "engine/graphics/text.h"

extern TextManager *g_text_manager;

/**
 * text_get_immediate_mode - current text_draw mode (signed byte at manager + 0x200); see text_set_immediate_mode.
 * @orig func_0012B390
 */
s32 text_get_immediate_mode(void)
{
    return (s32)(s8)g_text_manager->immediate_mode;
}
