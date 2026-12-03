/* @orig func_0012B900 0x0012B900 */
#include "ps2types.h"
#include "engine/graphics/text.h"

extern TextManager *g_text_manager;

/**
 * text_set_box - wrap box in the draw state (manager + 0xC4..0xD0): x/y offset and maximum width/height.
 * Only used when wrapping is enabled (text_set_wrap_enabled); text_layout_wrapped returns 0 for an empty box.
 * @orig func_0012B900
 */
void text_set_box(f32 x_offset, f32 y_offset, f32 max_width, f32 max_height)
{
    TextManager *mgr = g_text_manager;
    mgr->state.box_x = x_offset;
    mgr->state.box_y = y_offset;
    mgr->state.box_width = max_width;
    mgr->state.box_height = max_height;
}
