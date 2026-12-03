/* @orig func_0019F480 0x0019F480 */
#include "ps2types.h"

/*
 * func_0019F480
 *
 * Renders UI/HUD text and box elements for race/record notifications.
 * Calculates bounding dimensions, draws background box gradients/borders,
 * formats text labels using helper drawing and font scaling functions.
 */

/* Callee prototypes */
extern u8 *ui_string_resolve(u8 *str);
extern void ui_text_set_alpha(f32 param_1);
extern void ui_set_global_alpha(f32 param_1);
extern s32 strcmp(s32 param_1, void *param_2);
extern void ui_draw_line(s32 r, s32 g, s32 b, s32 x0, s32 y0, s32 x1, s32 y1, s32 thickness, s32 alpha_mode);
extern void ui_draw_rect(s32 r, s32 g, s32 b, s32 x0, s32 y0, s32 x1, s32 y1, s32 offset);
extern void ui_text_draw_time(s32 r, s32 g, s32 b, s32 x, s32 y, s32 val);
extern void ui_draw_frame_border(s32 unused0, s32 unused1, s32 unused2, s32 maxY, s32 maxX, s32 minY, s32 minX, s32 mode);
extern void ui_text_draw(s32 r, s32 g, s32 b, const void *text, s32 x, s32 y, s32 flag);
extern void ui_text_draw_int(s32 r, s32 g, s32 b, s32 val, s32 x, s32 y, s32 flag);
extern void ui_text_select_font(s32 param_1);
extern void ui_text_set_shadow(f32 scale_x, f32 scale_y);

extern u32 D_001F2A10[];

void ui_draw_record_card(f32 alpha, s32 x, s32 y, s32 width, s32 height,
                   const void *title, u8 *subtitle, s32 id_or_flag, s32 value)
{
    s32 centerX;
    s32 isCustom;
    s32 rightX;
    s32 bgAlpha;
    u8 *text;

    if (alpha <= 0.0f) {
        return;
    }

    ui_text_set_alpha(alpha);
    ui_set_global_alpha(alpha * 0.85f);

    rightX = x + width + 2;

    bgAlpha = -((s32)(alpha * 125.0f) + 1);
    ui_draw_rect(0x6a, 0x6c, 0xdc, x, y, rightX, y + height, bgAlpha);
    ui_draw_rect(0x1e, 0x1e, 0x1e, x, y, rightX, y + 0x16, -((s32)(alpha * 250.0f) + 1));
    /* 9th (stack) arg: the original re-reads the bgAlpha spill slot at sp+0xC0 */
    ui_draw_line(200, 0xb4, 0x3c, x, y + 0x16, rightX, y + 0x16, 1, bgAlpha);
    ui_draw_frame_border(0, 0, 0, x, y, x + width, y + height, 0);

    ui_text_set_shadow(1.0f, 1.0f);
    ui_text_select_font(0);

    centerX = x + (width < 0 ? (width + 1) >> 1 : width >> 1);

    ui_text_draw(0xe6, 0xe6, 0xe6, title, centerX, y + 3, 1);

    isCustom = 0;
    if (id_or_flag != 0) {
        if (strcmp(id_or_flag, (void *)0x1e8c50) == 0) {
            isCustom = 1;
        }
    }

    ui_text_set_shadow(2.0f, 1.0f);

    if (id_or_flag == 0 || isCustom) {
        ui_text_select_font(1);
        text = ui_string_resolve(subtitle);
        ui_text_draw(200, 200, 200, text, centerX - 2, y + 0x1b, 1);
        ui_text_select_font(0);

        if (isCustom) {
            ui_text_draw_int(0xe0, 0xe0, 10, value, centerX - 2, y + 0x36, 1);
        } else if (value <= 0) {
            ui_text_draw(0xe0, 0xe0, 10, (void *)D_001F2A10[-value], centerX - 2, y + 0x36, 1);
        } else {
            ui_text_draw_time(0xe0, 0xe0, 10, centerX - 0x20, y + 0x36, value);
        }
    } else {
        ui_text_select_font(1);
        text = ui_string_resolve(subtitle);
        ui_text_draw(200, 200, 200, text, centerX - 2, y + 0x1a, 1);

        text = ui_string_resolve((u8 *)id_or_flag);
        ui_text_draw(200, 200, 200, text, centerX - 2, y + 0x2d, 1);
        ui_text_select_font(0);

        if (value <= 0) {
            ui_text_draw(0xe0, 0xe0, 10, (void *)D_001F2A10[-value], centerX - 2, y + 0x46, 1);
        } else {
            ui_text_draw_time(0xe0, 0xe0, 10, centerX - 0x20, y + 0x46, value);
        }
    }

    ui_text_set_alpha(1.0f);
    ui_text_set_shadow(0.0f, 0.0f);
    ui_set_global_alpha(1.0f);
}
