/* @orig func_0012B970 0x0012B970 */
#include "ps2types.h"
#include "engine/graphics/text.h"

extern TextManager *g_text_manager;

/**
 * text_set_gradient_mode - draw-state byte at manager + 0x48. Non-zero selects the gradient-quad path in
 * text_render_string (stops come from text_set_gradient_stop); the value is copied into queued entries.
 * @orig func_0012B970
 */
void text_set_gradient_mode(u8 gradient_mode)
{
    g_text_manager->state.gradient_mode = gradient_mode;
}
