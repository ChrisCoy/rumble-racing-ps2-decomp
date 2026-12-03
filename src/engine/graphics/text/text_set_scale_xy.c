/* @orig func_0012B880 0x0012B880 */
#include "ps2types.h"
#include "engine/graphics/text.h"

extern TextManager *g_text_manager;

/**
 * text_set_scale_xy - glyph scale in the draw state (manager + 0xB4 / 0xB8, both default 1.0).
 * scale_x also scales measured widths; scale_y is the line-height scale used by text_layout_wrapped.
 * @orig func_0012B880
 */
void text_set_scale_xy(f32 scale_x, f32 scale_y)
{
    TextManager *mgr = g_text_manager;
    mgr->state.scale_x = scale_x;
    mgr->state.scale_y = scale_y;
}
