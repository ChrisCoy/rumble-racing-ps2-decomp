/* @orig func_001A4D30 0x001A4D30 */
#include "ps2types.h"

extern f32 g_ui_text_shadow_dist; /* D_001F2B20 */
extern f32 g_ui_text_shadow_alpha; /* D_001F2B24 */

/**
 * ui_text_set_shadow - set the UI text drop shadow: `distance` in pixels clamped to -128 .. 128 (ui_text_draw draws a
 * shadow only when it is > 0) and `opacity` clamped to 0.0 .. 1.0. 18 callers.
 * @orig func_001A4D30
 */
void ui_text_set_shadow(f32 distance, f32 opacity) {
    if (distance < -128.0f) {
        distance = -128.0f;
    } else if (distance > 128.0f) {
        distance = 128.0f;
    }
    g_ui_text_shadow_dist = distance;
    if (opacity < 0.0f) {
        opacity = 0.0f;
    } else if (opacity > 1.0f) {
        opacity = 1.0f;
    }
    g_ui_text_shadow_alpha = opacity;
}
