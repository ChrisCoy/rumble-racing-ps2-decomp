/* @orig func_001A2130 0x001A2130 */
#include "ps2types.h"

extern void sprintf(void *buf, const char *format, s32 minutes, s32 seconds, s32 hundredths); /* func_0011AA40 */
extern void ui_text_draw(s32 r, s32 g, s32 b, void *buf, u32 x, u32 y, s32 align); /* func_001A32F0 */
extern void text_get_width_px(void *buf); /* func_001A4E20 */

extern char D_001E8D30[]; /* "%d:%02d.%02d" lap/race time format string */

/**
 * ui_text_draw_time - format hundredths of a second as mm:ss.cs and draw it when RGB >= 0.
 *
 * Returns the pixel width (via text_get_width_px) in $v0.
 * 7 callers.
 * @orig func_001A2130
 */
void ui_text_draw_time(s32 r, s32 g, s32 b, u32 x, u32 y, s32 total_hundredths)
{
    u8 buffer[16];
    s32 total_seconds;
    s32 hundredths;
    s32 minutes;
    s32 seconds;

    total_seconds = total_hundredths / 100;
    hundredths = total_hundredths % 100;
    minutes = total_seconds / 60;
    seconds = total_seconds % 60;

    sprintf(buffer, D_001E8D30, minutes, seconds, hundredths);

    if (r >= 0 && g >= 0 && b >= 0) {
        ui_text_draw(r, g, b, buffer, x, y, 0);
    }

    text_get_width_px(buffer);
}
