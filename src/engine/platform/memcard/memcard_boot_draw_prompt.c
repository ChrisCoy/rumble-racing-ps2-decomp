/* @orig func_00167A20 0x00167A20 */
#include "ps2types.h"

/*
 * External function prototypes
 */
extern void ui_draw_focus_particles(f32 arg0, f32 arg1);
extern void ui_text_set_outline(f32 arg0);
extern void ui_text_set_shadow(f32 arg0, f32 arg1);
extern void ui_text_draw(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);

/*
 * Global variables at $gp offsets
 */
extern s32 D_0000099C;
extern s32 D_00000988;
extern s32 D_00000984;

/*
 * func_00167A20:
 * Computes an animated oscillating offset/interpolation factor based on a global frame
 * counter D_0000099C, configuring coordinate transforms and issuing rendering / drawing calls.
 */
void memcard_boot_draw_prompt(u8 *param_1)
{
    s32 step;
    s32 factor;
    s32 half;

    step = D_0000099C * 10;
    factor = step & 0x1FF;
    if (step < 0) {
        if (factor != 0) {
            factor -= 0x200;
        }
    }

    if (factor >= 0x100) {
        factor = 0x1FF - factor;
    }

    if (*param_1 == 0) {
        ui_draw_focus_particles(182.0f, 294.0f);
        ui_text_set_outline((f32)factor / 256.0f);
        ui_text_set_shadow(2.0f, 0.5f);

        half = factor / 2;
        ui_text_draw(half + 0x80, half + 0x80, 0x3C, D_00000988, 0xCB, 0x121, 1);

        ui_text_set_shadow(0.0f, 0.0f);
        ui_text_set_outline(0.0f);
        ui_text_draw(0x82, 0x82, 0x82, D_00000984, 0x130, 0x121, 1);
    } else {
        ui_text_draw(0x82, 0x82, 0x82, D_00000988, 0xCB, 0x121, 1);
        ui_draw_focus_particles(271.0f, 294.0f);
        ui_text_set_outline((f32)factor / 256.0f);
        ui_text_set_shadow(2.0f, 0.5f);

        half = factor / 2;
        ui_text_draw(half + 0x80, half + 0x80, 0x3C, D_00000984, 0x130, 0x121, 1);

        ui_text_set_shadow(0.0f, 0.0f);
        ui_text_set_outline(0.0f);
    }

    D_0000099C++;
}
