/* @orig func_001A4CE0 0x001A4CE0 */
#include "ps2types.h"

extern f32 g_ui_text_alpha; /* D_001ECDFC */

/**
 * ui_text_set_alpha - set the alpha of UI text, clamped to 0.0 .. 1.0 (g_ui_text_alpha is the alpha byte source of the
 * colour words ui_text_draw writes). 4 callers.
 * @orig func_001A4CE0
 */
void ui_text_set_alpha(f32 alpha) {
    f32 value = 1.0f;
    if (alpha < 0.0f) {
        value = 0.0f;
    } else if (alpha <= 1.0f) {
        value = alpha;
    }
    g_ui_text_alpha = value;
}
