/* @orig func_0018A700 0x0018A700 */
#include "ps2types.h"

extern s32 pad_get_type(s32 a0); /* func_00123160 */
extern void ui_pad_poll(void); /* func_00188ED0 */
extern s32 ui_pad_button_hit(s32 a0, s32 a1, s32 a2); /* func_00189090 */
extern void ui_pad_update_repeat(void); /* func_00189190 */
extern void frontend_reset_records(s16 a0, s32 a1); /* func_001891E0 */
extern void ui_draw_menu_item(s32 sel_x, s32 sel_y, s32 sel_z, void *items, s32 index); /* func_0019BA90 */
extern void ui_draw_menu_widget(s32 param_1, s32 param_2, s32 param_3, s32 param_4, const char *param_5); /* func_0019BE70 */
extern void ui_draw_info_box(s32 a0, s32 a1, u32 a2); /* func_0019D4D0 */
extern s8 ui_menu_navigate(u32 a0, s32 a1); /* func_0019F880 */
extern void ui_menu_init_items(u32 a0, s32 a1); /* func_0019FA20 */
extern void ui_select_bimg(s32 a0); /* func_001A0090 */
extern void ui_draw_wave_background(s32 a0); /* func_001A0180 */
extern s32 ui_dialog_prompt(s32 a0, s32 a1, s32 a2, void *a3, s32 a4); /* func_001A2240 */
extern void ui_draw_help_banner(s32 arg0, const char *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5); /* func_001A27A0 */
extern void ui_highlight_pulse(u32 *a0, u32 *a1, u32 *a2, s32 a3); /* func_001A4800 */
extern s32 ui_string_get(s32 a0); /* func_001A75A0 */
extern void audio_play_ui_sfx(s32 a0, s32 a1); /* func_001AB7D0 */

extern u8 D_0022871A;
extern u8 D_00228877;
extern u8 D_00228878;
extern u8 D_00228879;
extern u8 D_00228880;
extern u8 D_0022AC7D;

/* Renders and handles input for the game settings / championship options screen. */
void frontend_screen_settings(void) {
    u32 sp44, sp48, sp4c;
    u32 s2 = GP32(0x120c);
    s16 d0;
    s32 s0;
    u32 s1;

    if (*(u8 *)(s2 + 6) != 0) {
        ui_select_bimg(15);
        ui_menu_init_items(s2 + 0xe00, 6);
        D_0022871A = 2;
        *(s16 *)(s2 + 0xc4) = -1;
        *(u8 *)(s2 + 0x918) = 0;
    }

    ui_draw_wave_background(20000);
    d0 = *(s16 *)(s2 + 0xd0);
    if (d0 >= 0x1f) {
        u32 *p = *(u32 **)(s2 + (*(u8 *)(s2 + 8) << 5) + 0xe0c);
        if (p != 0) {
            s32 x = (*(s16 *)((u8 *)p + 4) * d0) >> 10;
            s32 y = (*(s16 *)((u8 *)p + 6) * d0) >> 10;
            ui_draw_info_box(x, y, *p);
        }
    }

    ui_draw_help_banner(0, (const char *)*(u32 *)(s2 + (*(u8 *)(s2 + 8) << 5) + 0xe08), 0x21, 400, 0x24, 0x1da); /* original also zeroes $t2 (unused by callee) */

    s0 = 0;
    s1 = s2;
    do {
        s32 val = 0;
        ui_highlight_pulse(&sp44, &sp48, &sp4c, s0 == *(u8 *)(s2 + 8));
        ui_draw_menu_item(sp44, sp48, sp4c, (void *)(s2 + 0xe00), s0); /* original also sets $t1=6 (unused by callee) */
        if (s0 == 4) {
            val = *(s32 *)(ps2_gp + 0x1350 + (D_00228880 << 2));
        } else if (s0 == 3) {
            val = *(s32 *)(ps2_gp + 0x1358 + (D_00228879 << 2));
        } else if (s0 == 2) {
            val = *(s32 *)(ps2_gp + 0x1360 + (D_00228878 << 2));
        } else if (s0 == 1) {
            val = *(s32 *)(ps2_gp + 0x1368 + (D_00228877 << 2));
        }
        if (val != 0) {
            ui_draw_menu_widget(sp44, sp48, sp4c, (s32)(s1 + 0xe00), (const char *)val); /* original also sets $t1=1 (unused by callee) */
        }
        s0++;
        s1 += 0x20;
    } while (s0 < 6);

    ui_pad_poll();

    if (*(u8 *)(s2 + 0x918) == 1) {
        s32 str = ui_string_get(0xaf0);
        if (ui_dialog_prompt(0, 100, str, 0, -1) != -1) {
            *(u8 *)(s2 + 0x918) = 0;
        }
    } else if (*(u8 *)(s2 + 0x918) == 2) {
        s32 str = ui_string_get(0xaf1);
        if (ui_dialog_prompt(0, 100, str, 0, -1) != -1) {
            *(u8 *)(s2 + 0x918) = 0;
        }
    } else {
        s16 c4 = *(s16 *)(s2 + 0xc4);
        if (c4 == -1) {
            s8 r = ui_menu_navigate(s2 + 0xe00, 6);
            if (r == 0) {
                s0 = 0;
                if (ui_pad_button_hit(0x8000, -1, 1) != 0) {
                    s0 = -1;
                } else if (ui_pad_button_hit(0x2000, -1, 1) != 0) {
                    s0 = 1;
                }
                if (s0 != 0) {
                    u8 sel = *(u8 *)(s2 + 8);
                    if (sel == 4) {
                        s32 v = D_00228880 + s0;
                        if (v < 0) v += 2;
                        else if (v >= 2) v -= 2;
                        D_00228880 = (u8)v;
                    } else if (sel == 3) {
                        s32 v = D_00228879 + s0;
                        if (v < 0) v += 2;
                        else if (v >= 2) v -= 2;
                        D_00228879 = (u8)v;
                    } else if (sel == 2) {
                        s32 v = D_00228878 + s0;
                        if (v < 0) v += 2;
                        else if (v >= 2) v -= 2;
                        D_00228878 = (u8)v;
                    } else if (sel == 1) {
                        s32 v = D_00228877 + s0;
                        if (v < 0) v += 2;
                        else if (v >= 2) v -= 2;
                        D_00228877 = (u8)v;
                    } else {
                        s0 = 0;
                    }
                    *(s8 *)(s2 + 0xc) = (s8)s0;
                }
            } else if (r == -1) {
                u8 sel = *(u8 *)(s2 + 8);
                if (sel == 3) {
                    D_0022AC7D = 0;
                    *(s16 *)(s2 + 0xc4) = D_00228879;
                    audio_play_ui_sfx(0x48, -1);
                } else if (sel == 2) {
                    if (D_00228878 == 0) {
                        *(s16 *)(s2 + 4) = 800;
                    } else if (D_00228878 == 1) {
                        *(s16 *)(s2 + 4) = 700;
                    }
                }
            } else if (*(s16 *)(s2 + 4) == 0x44c) {
                if (D_00228877 == 0 && *(s8 *)(s2 + 0xf8) != 0) {
                    *(u8 *)(s2 + 0x918) = 1;
                    *(s16 *)(s2 + 4) = -1;
                    audio_play_ui_sfx(0x4c, -1);
                } else if (D_00228877 + 1 == 2 && (pad_get_type(0) < 2 || pad_get_type(1) < 2)) {
                    *(u8 *)(s2 + 0x918) = 2;
                    *(s16 *)(s2 + 4) = -1;
                    audio_play_ui_sfx(0x4c, -1);
                } else {
                    s32 idx = 0;
                    D_0022871A = D_00228877 + 1;
                    for (idx = 0; idx < D_0022871A; idx++) {
                        *(u8 *)(s2 + idx + 0x919) = 0;
                    }
                }
            }
        } else if (c4 < 2) {
            s32 str = ui_string_get(c4 == 0 ? 0x8fc : 0x8fd);
            s32 res = ui_dialog_prompt(0, 100, str, &D_0022AC7D, -1);
            if (res != -1) {
                if (res != 0) {
                    frontend_reset_records(*(s16 *)(s2 + 0xc4), 0);
                    *(u8 *)(s2 + 0xd3) = 1;
                    *(s16 *)(s2 + 0xc4) += 10;
                } else {
                    *(s16 *)(s2 + 0xc4) = -1;
                }
            }
        } else {
            s32 str = ui_string_get(c4 == 10 ? 0x8fe : 0x8ff);
            if (ui_dialog_prompt(0, 100, str, 0, -1) != -1) {
                *(s16 *)(s2 + 0xc4) = -1;
            }
        }
    }

    ui_pad_update_repeat();
}
