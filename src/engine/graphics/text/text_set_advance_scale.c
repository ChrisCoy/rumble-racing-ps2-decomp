/* @orig func_0012B870 0x0012B870 */
#include "ps2types.h"
#include "engine/graphics/text.h"

extern TextManager *g_text_manager;

/**
 * text_set_advance_scale - overall glyph-advance scale in the draw state (manager + 0xB0, default 1.0).
 * text_render_string multiplies every glyph advance by it and text_measure_width folds it (times scale_x)
 * into its width factor, so measuring and drawing stay consistent.
 * @orig func_0012B870
 */
void text_set_advance_scale(f32 scale)
{
    g_text_manager->state.advance_scale = scale;
}
