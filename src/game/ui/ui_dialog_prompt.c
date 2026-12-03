/* @orig func_001A2240 0x001A2240 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 ui_pad_button_hit(u32 btn, u32 pad_idx, s32 mode);
extern void ui_draw_line(s32 r, s32 g, s32 b, s32 x0, s32 y0, s32 x1, s32 y1, s32 thickness, s32 alpha_mode); /* func_001A1780 */
extern void ui_draw_rect(s32 r, s32 g, s32 b, s32 x0, s32 y0, s32 x1, s32 y1, s32 mode);
extern void ui_draw_help_banner(u32 pad_idx, u32 unk_flag, s32 x0, s32 y0, s32 x1, s32 x2);
extern void ui_draw_frame_border(s32 r, s32 g, s32 b, s32 x0, s32 y0, s32 x1, s32 y1, s32 unk);
extern void ui_text_draw(s32 r, s32 g, s32 b, u32 str_id, s32 x, s32 y, s32 unk);
extern s32 ui_text_draw_wrapped(s32 r, s32 g, s32 b, u32 text_id, s32 x0, s32 y0, s32 x1, s32 y1, s32 alignment);
extern void ui_highlight_pulse(s32 *out_color, s32 *out_unused, s32 *out_base_col, s32 unk);
extern void ui_text_select_font(s32 unk);
extern u32  ui_string_get(u32 string_id);
extern void audio_play_ui_sfx(s32 sound_id, s32 volume);

/* Global state pointer referenced via $gp offsets */
extern u8 *D_001F28FC;
extern u32 D_001F2AA0[];

/**
 * ui_dialog_prompt - render a modal Yes/No or OK dialog box and handle pad input.
 *
 * Returns 1 (OK/Yes), 0 (Cancel/No), or -1 (still open).
 * 9 callers.
 * @orig func_001A2240
 */
s32 ui_dialog_prompt(s32 posX, s32 posY, u32 textId, u8 *toggleState, u32 padIdx)
{
    s32 result = -1;
    s32 top;
    s32 left;
    s32 right;
    s32 bottom;
    s32 colorIdx;
    s32 baseColor;
    s32 highlightColor;
    s32 dummy;
    s32 midX;
    s32 textR;
    s32 textG;
    s32 textB;
    u32 textStr;

    D_001F28FC[0xD3] = 0;

    if (posX == 0) {
        posX = 0x9E;
    }

    top = (s16)(posY + 0x10);
    if (posY == 0) {
        posY = 0x51;
        top = (s16)(posY + 0x10);
    }

    left = (s16)posX;
    right = (s16)(posX + 0xCC);
    bottom = (s16)(posY + 0x7E);

    ui_draw_rect(0x4B, 0x4B, 0x4B, left, top, right + 1, bottom, 0);
    ui_draw_rect(0, 0, 0, left, bottom - 0x17, right + 1, bottom, 0);

    if (toggleState == NULL) {
        ui_text_select_font(0);  /* original: move $a0,$zero in the delay slot */
    }

    ui_draw_help_banner(padIdx, D_001F2AA0[toggleState != NULL ? 0x1C : 0x1D],
                  left + 6, bottom - 0x13, left + 5, right - 4);

    ui_draw_line(100, 100, 100, left, bottom - 0x17, right, bottom - 0x17, 1, 0);
    ui_draw_frame_border(0x96, 0x96, 0x96, left, top, right, bottom, 1);
    ui_text_select_font(0);

    ui_highlight_pulse(&colorIdx, &dummy, &baseColor, 1);

    highlightColor = baseColor + 0x14;
    ui_text_draw_wrapped(0xE0, 0xE0, 10, textId, left + 10, top + 4, right - 10, bottom - 0x15, 1);
    ui_text_select_font(1);

    if (toggleState != NULL) {
        s32 center = left + right;
        if (center < 0) {
            center++;
        }
        center >>= 1;

        right = center - 0x1E;
        left = center + 0x1E;

        if (*toggleState != 0) {
            ui_draw_rect(0, 0, 0, right - 0x16, bottom - 0x34, right + 0x16, bottom - 0x1F, 0);
            ui_draw_frame_border(0x30, 0x30, 0x3A, right - 0x16, bottom - 0x34, right + 0x16, bottom - 0x1F, 0);
        } else {
            ui_draw_rect(0, 0, 0, left - 0x16, bottom - 0x34, left + 0x16, bottom - 0x1F, 0);
            ui_draw_frame_border(0x30, 0x30, 0x3A, left - 0x16, bottom - 0x34, left + 0x16, bottom - 0x1F, 0);
        }

        if (*toggleState != 0) {
            textB = highlightColor;
            textR = colorIdx * 3 + 0xB8;
            textG = textR;
        } else {
            textB = 0xA0;
            textR = 0xA0;
            textG = 0xA0;
        }
        textStr = ui_string_get(0xFA5);
        ui_text_draw(textR, textG, textB, textStr, right - 2, bottom - 0x34, 1);

        if (*toggleState == 0) {
            textB = highlightColor;
            textR = colorIdx * 3 + 0xB8;
            textG = textR;
        } else {
            textB = 0xA0;
            textR = 0xA0;
            textG = 0xA0;
        }
        textStr = ui_string_get(0xFA6);
        ui_text_draw(textR, textG, textB, textStr, left - 2, bottom - 0x34, 1);
    } else {
        midX = left + right;
        if (midX < 0) {
            midX++;
        }
        midX >>= 1;

        ui_draw_rect(0, 0, 0, midX - 0x16, bottom - 0x34, midX + 0x16, bottom - 0x1F, 0);
        ui_draw_frame_border(0x30, 0x30, 0x3A, midX - 0x16, bottom - 0x34, midX + 0x16, bottom - 0x1F, 0);

        textStr = ui_string_get(0xFA7);
        ui_text_draw(0xC0, 0xC0, highlightColor, textStr, midX - 2, bottom - 0x34, 1);
    }

    if (ui_pad_button_hit(0x40, padIdx, 1) != 0) {
        if (toggleState == NULL || *toggleState != 0) {
            audio_play_ui_sfx(0x48, -1);
            result = 1;
        } else {
            audio_play_ui_sfx(0x5C, -1);
            result = 0;
        }
    } else if (ui_pad_button_hit(0x10, padIdx, 1) != 0) {
        audio_play_ui_sfx(0x5C, -1);
        result = 0;
    } else if (toggleState != NULL) {
        s32 toggled = 0;

        if (ui_pad_button_hit(0x8000, padIdx, 1) != 0) {
            if (*toggleState == 0) {
                toggled = 1;
            }
        } else if (ui_pad_button_hit(0x2000, padIdx, 1) != 0) {
            if (*toggleState != 0) {
                toggled = 1;
            }
        }

        if (toggled != 0) {
            *toggleState = (*toggleState == 0);
            D_001F28FC[0x0C] = 1;
        }
    }

    *(u32 *)&D_001F28FC[0x18] = 0;
    *(u32 *)&D_001F28FC[0x1C] = 0;
    if (result == -1) {
        D_001F28FC[0xD3] = 1;
    } else {
        D_001F28FC[0xD3] = 0;
    }

    return result;
}
