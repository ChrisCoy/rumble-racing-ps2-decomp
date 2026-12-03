/* @orig func_001A3C00 0x001A3C00 */
#include "ps2types.h"

extern void sprintf(void *dest, const char *format, ...);
extern void ui_text_draw(u32 a0, u32 a1, u32 a2, void *a3, u32 arg4, u32 arg5, u32 arg6); /* func_001A32F0 */
extern char D_001E8D48[]; /* "%i" */

/**
 * ui_text_draw_int - draw a number: formats `value` with "%i" into a 16-byte buffer and calls ui_text_draw with that
 * string; the other arguments are ui_text_draw's (r, g, b, then x, y, align). 5 callers.
 * @orig func_001A3C00
 */
void ui_text_draw_int(u32 r, u32 g, u32 b, u32 value, u32 pos_x, u32 pos_y, u32 align_mode) {
    u8 temp_buf[16];
    sprintf(temp_buf, D_001E8D48, value);
    ui_text_draw(r, g, b, temp_buf, pos_x, pos_y, align_mode);
}
