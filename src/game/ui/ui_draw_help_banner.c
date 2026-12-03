/* @orig func_001A27A0 0x001A27A0 */
#include "ps2types.h"

/* Extern declarations */
extern void strcpy(char *dst, const char *src); /* func_0011AF44 */
extern s32 strlen(const char *str); /* func_0011B058 */
extern s32 pad_get_type(s32 arg0); /* func_00123160 */
extern s32 ui_text_draw(s32 r, s32 g, s32 b, u32 param_4, s32 posX, s32 posY, s32 alignMode); /* func_001A32F0 */
extern void ui_text_draw_clipped_scroll(s32 a0, s32 a1, s32 a2, char *a3, s32 a4, s32 a5, s32 a6, s32 a7); /* func_001A4310 */
extern void ui_text_select_font(s32 a0); /* func_001A4C50 */
extern void ui_text_set_shadow(f32 f12, f32 f13); /* func_001A4D30 */
extern s32 text_get_width_px(const char *str); /* func_001A4E20 */

extern u8 *D_001F28FC;
extern s32 D_001F22B8;
extern u8 g_ui_text_icons_enabled; /* D_001ECC31 */
extern char D_001E8D44[];

/**
 * ui_draw_help_banner - format button-prompt markup and render a scrolling or centered help banner.
 *
 * Adapts button tokens when pad_get_type == 10 (wheel), measures width, and renders via
 * ui_text_draw_clipped_scroll (scrolling) or ui_text_draw (centered).
 * 20 callers.
 * @orig func_001A27A0
 */
void ui_draw_help_banner(s32 arg0, const char *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5)
{
    s32 mode;
    s32 textWidth;
    s32 diff;
    char *outBuf;

    mode = pad_get_type(arg0 == 1);
    if (arg1 == NULL || mode < 2 || D_001F28FC[0xF9] != 0) {
        return;
    }

    if (pad_get_type(0) < 2) {
        return;
    }

    outBuf = (char *)(D_001F28FC + 0x23);

    if (mode == 10) {
        s32 inLen;
        s32 outLen;
        s32 i;

        *outBuf = '\0';
        outLen = 0;
        inLen = strlen(arg1);

        for (i = 0; i < inLen; i++) {
            char c = arg1[i];

            if (c == 'R') {
                outBuf[outLen] = 'R';
                if (arg1[i + 1] == '1') {
                    outLen++;
                    i++;
                    outBuf[outLen] = ' ';
                }
            } else if (c == 'L') {
                outBuf[outLen] = 'L';
                if (arg1[i + 1] == '1') {
                    i++;
                }
            } else if (c == '~') {
                outBuf[outLen] = ' ';
                outLen++;
                outBuf[outLen] = 'B';
            } else if (c == '*') {
                outBuf[outLen] = ' ';
                outLen++;
                outBuf[outLen] = 'I';
            } else if (c == '#') {
                outBuf[outLen] = ' ';
                outLen++;
                outBuf[outLen] = 'I';
                outLen++;
                outBuf[outLen] = ' ';
                outLen++;
                outBuf[outLen] = 'I';
            } else if (c == '@') {
                outBuf[outLen] = 'A';
            } else {
                outBuf[outLen] = c;
            }

            outLen++;
            outBuf[outLen] = '\0';
        }
    } else {
        strcpy(outBuf, arg1);
    }

    ui_text_select_font(0);
    textWidth = text_get_width_px(outBuf);

    diff = arg5 - arg4;
    if (diff != 0 && D_001F28FC[0xD3] != 0) {
        return;
    }

    if (diff < textWidth && diff > 0) {
        s32 spacerWidth;
        s32 loopWidth;
        s32 scrollOffset;
        s32 basePos;

        spacerWidth = text_get_width_px((const char *)&D_001E8D44);
        loopWidth = (s32)((f32)textWidth + (f32)spacerWidth * 4.0f);

        g_ui_text_icons_enabled = 0;
        scrollOffset = ((D_001F22B8 * 5) / 76) % loopWidth;
        basePos = arg4 - scrollOffset;

        /* Shadow pass */
        ui_text_draw_clipped_scroll(5, 5, 5, outBuf, basePos + 1, arg3 + 1, (s32)(f32)arg4, (s32)(f32)arg5);
        ui_text_draw_clipped_scroll(5, 5, 5, outBuf, loopWidth + basePos + 1, arg3 + 1, (s32)(f32)arg4, (s32)(f32)arg5);

        /* Main text pass */
        g_ui_text_icons_enabled = 1;
        ui_text_draw_clipped_scroll(0xE0, 0xE0, 10, outBuf, basePos, arg3, (s32)(f32)arg4, (s32)(f32)arg5);
        ui_text_draw_clipped_scroll(0xE0, 0xE0, 10, outBuf, loopWidth + basePos, arg3, (s32)(f32)arg4, (s32)(f32)arg5);
    } else {
        ui_text_set_shadow(1.0f, 0.9f);
        ui_text_draw(0xE0, 0xE0, 10, (u32)outBuf, arg2, arg3, 0);
        ui_text_set_shadow(0.0f, 0.0f);
    }
}
