/* @orig func_001A4DD0 0x001A4DD0 */
#include "ps2types.h"

/**
 * ui_text_set_outline - set the UI text outline strength, clamped to 0.0 .. 3.0 (ui_text_draw draws its outline rings
 * when it is > 0 and scales their alpha by it). 8 callers.
 * @orig func_001A4DD0
 */
void ui_text_set_outline(f32 strength) {
    extern f32 g_ui_text_outline; /* D_001F2B28 */
    f32 value = strength;
    if (value < 0.0f) {
        value = 0.0f;
    } else {
        union {
            u32 bits;
            f32 value;
        } limit;
        limit.bits = 0x40400000; /* 3.0f */
        if (value > limit.value) {
            value = limit.value;
        }
    }
    g_ui_text_outline = value;
}
