/* @orig func_001A3C90 0x001A3C90 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern void ui_text_select_font(s32 mode); /* func_001A4C50 */
extern s32 text_get_width_px(u32); /* func_001A4E20 */
extern void ui_draw_rect(s32, s32, s32, s32, s32, s32, s32, s32); /* func_001A1CF0 */
extern void ui_draw_frame_border(s32, s32, s32, s32, s32, s32, s32, s32); /* func_001A2C50 */
extern void ui_text_draw(s32, s32, s32, u32, s32, s32, s32); /* func_001A32F0 */

/**
 * ui_draw_button_box - draw a labelled UI button box (background rect, frame border, and text).
 *
 * 5 callers.
 * @orig func_001A3C90
 */
void ui_draw_button_box(s32 mode, u32 arg1, s32 posX, s32 posY)
{
    s32 stackCc = 0;
    s32 stackD0 = 0;
    s32 stackE0 = 0;
    u8 stackB0 = 0;

    s32 s0 = 0;
    s32 s1 = 0;
    s32 s2 = 0;
    s32 s3 = 0;
    s32 s7 = 0;
    s32 fp = 0;

    s32 offset1;
    s32 offset2;
    s32 halfH;
    s32 left;
    s32 bottom;
    s16 savedVal;

    savedVal = *(s16 *)GP32(0x120C);
    *(s16 *)GP32(0x120C) = -1;

    ui_text_select_font(0);
    halfH = text_get_width_px(arg1);

    if (halfH < 16) {
        halfH = 16;
    }

    if (mode == 0) {
        s0 = 0xA0;
        s3 = 1;
        s1 = 0xAA;
        fp = s0;
        s2 = s1;
        s7 = s3;
        stackCc = s0;
        stackD0 = s0;
        stackE0 = s3;
        stackB0 = 1;
    } else if (mode == 1) {
        s2 = 0x28;
        s0 = 0xA0;
        stackE0 = 0x19;
        s1 = 0xAA;
        s7 = 0x1E;
        s3 = 0x15;
        fp = s2;
        stackCc = s2;
        stackD0 = s0;
        stackB0 = 0;
    } else if ((u32)(mode - 2) < 2) {
        s2 = 0x1E;
        s1 = 0x6E;
        s7 = 0x1D;
        s0 = s1;
        fp = s2;
        stackCc = s2;
        stackD0 = s1;
        stackE0 = s7;
        s3 = 0;
        stackB0 = 0;
    }

    offset1 = (mode == 3) ? 5 : 0;
    offset2 = (mode == 3) ? 5 : 0;

    if (halfH < 0) {
        halfH = (halfH + 1) >> 1;
    } else {
        halfH = halfH >> 1;
    }

    left = posX - halfH;
    bottom = posX + halfH + 6;

    ui_draw_rect(
        stackCc,
        fp,
        s2,
        left - 5,
        (posY - 3) - offset2,
        bottom,
        posY + 0x11 + offset1,
        stackB0
    );

    offset1 = (mode == 3) ? 5 : 0;
    offset2 = (mode == 3) ? 5 : 0;

    ui_draw_frame_border(
        s0,
        stackD0,
        s1,
        left - 6,
        (posY - 3) - offset2,
        bottom,
        posY + 0x11 + offset1,
        0
    );

    ui_text_draw(
        s7 << 3,
        stackE0 << 3,
        s3 << 3,
        arg1,
        posX,
        posY,
        1
    );

    *(s16 *)GP32(0x120C) = savedVal;
}
