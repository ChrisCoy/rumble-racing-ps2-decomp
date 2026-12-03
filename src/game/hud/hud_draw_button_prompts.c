/* @orig func_001AF580 0x001AF580 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u8 fptoui(f32); /* func_001200A8 */
extern void text_draw(f32, f32, void *); /* func_0012B3A0 */
extern void text_set_scale_xy(f32, f32); /* func_0012B880 */
extern f32 text_get_width(void *); /* func_0012B890 */
extern void text_set_flags(u32 value); /* func_0012B8F0 */
extern void gfx_draw_quad_solid(f32, f32, f32, f32, void *); /* func_001AEC40 */
extern void gfx_draw_quad_textured(f32, f32, f32, f32, f32, f32, f32, s32, s32); /* func_001AEE10 */

/*
 * External data / addresses
 */
extern u8 D_001ED060[];
extern u8 *g_text_manager; /* D_001E9AB0 */
extern f32 D_001ECFB0;
extern f32 D_001ECFB4;
extern f32 D_001ECFB8;
extern f32 D_001ECFBC;
extern void *D_001ECE3C;
extern void *D_001ECE40;
extern void *D_001ECE44;

/*
 * func_001AF580
 *
 * Renders or lays out a menu / dialog box with action buttons ("Change", "Accept", "Exit").
 * Calculates positions based on mode/flag (param_2), displays background and text elements,
 * updates color states, and draws button prompts/icons with func_001AEE10.
 */
void hud_draw_button_prompts(f32 param_1, s32 param_2) {
    f32 width;
    f32 x_base;
    f32 btn1_x;
    f32 btn2_x;
    f32 btn3_x;
    f32 y_change;
    f32 y_btn;
    f32 btn_offset;
    u8 *buf;

    if (param_2 == 0) {
        width = 109.0f;
    } else {
        width = 128.0f;
    }

    x_base = 256.0f - (width * 0.5f);

    if (param_2 == 0) {
        btn1_x = 2.0f + x_base;
        btn2_x = 19.0f + x_base;
    } else {
        btn1_x = 12.0f + x_base;
        btn2_x = 2.0f + x_base;
        btn3_x = 74.0f + x_base;
    }

    gfx_draw_quad_solid(
        x_base * 0.0019569471f,
        param_1 * 0.0022371365f,
        width * 0.0019569471f,
        0.087248325f,
        &D_001ED060
    );

    text_set_flags(0);

    buf = g_text_manager;
    buf[0xDC] = 0x12;

    buf[0x94] = fptoui(255.0f * D_001ECFB0);
    buf[0x95] = fptoui(255.0f * D_001ECFB4);
    buf[0x96] = fptoui(255.0f * D_001ECFB8);
    buf[0x97] = fptoui(255.0f * D_001ECFBC);

    text_set_scale_xy(1.0f, 1.0f);

    y_change = 2.0f + param_1;
    text_draw(0.0019569471f * btn1_x, 0.0022371365f * y_change, D_001ECE3C);

    y_btn = 0.0022371365f * (20.0f + param_1);
    text_draw(0.0019569471f * btn2_x, y_btn, D_001ECE40);

    if (param_2 != 0) {
        text_draw(0.0019569471f * btn3_x, y_btn, D_001ECE44);
        btn_offset = text_get_width(D_001ECE44);
        gfx_draw_quad_textured(
            1.0f,
            (btn3_x + (512.0f * btn_offset)) + 3.0f,
            21.0f + param_1,
            0.0f,
            0.0f,
            16.0f,
            16.0f,
            0,
            0x80
        );
    }

    btn_offset = text_get_width(D_001ECE40);
    gfx_draw_quad_textured(
        1.0f,
        (btn2_x + (512.0f * btn_offset)) + 3.0f,
        21.0f + param_1,
        0.0f,
        0.0f,
        16.0f,
        16.0f,
        0x10,
        0x80
    );

    btn_offset = text_get_width(D_001ECE3C);
    btn1_x = btn1_x + (512.0f * btn_offset);

    gfx_draw_quad_textured(
        1.0f,
        3.0f + btn1_x,
        y_change,
        0.0f,
        0.0f,
        22.0f,
        16.0f,
        0x20,
        0x90
    );

    gfx_draw_quad_textured(
        1.0f,
        18.0f + btn1_x,
        6.0f + param_1,
        0.0f,
        0.0f,
        32.0f,
        12.0f,
        0x20,
        0x80
    );
}
