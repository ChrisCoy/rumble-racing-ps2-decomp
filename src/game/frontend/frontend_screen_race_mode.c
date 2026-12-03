/* @orig func_00189D50 0x00189D50 */
#include "ps2types.h"

extern void ui_pad_poll(void);
extern s32 ui_pad_button_hit(s32 a0, s32 a1, s32 a2);
extern void ui_pad_update_repeat(void);
extern void ui_draw_menu_item(u32 a0, u32 a1, u32 a2, u32 a3, s32 a4);
extern void ui_draw_menu_widget(u32 a0, u32 a1, u32 a2, u32 a3, s32 a4);
extern void ui_draw_info_box(s32 a0, s32 a1, u32 a2);
extern s32 ui_menu_navigate(u32 a0, s32 a1);
extern void ui_menu_init_items(u32 a0, s32 a1);
extern void ui_select_bimg(s32 a0);
extern void ui_draw_wave_background(s32 a0);
extern s32 ui_dialog_prompt(s32 a0, s32 a1, s32 a2, s32 a3, s32 a4);
extern void ui_draw_help_banner(s32 a0, u32 a1, s32 a2, s32 a3, s32 a4, s32 a5);
extern void ui_highlight_pulse(u32 *a0, u32 *a1, u32 *a2, s32 a3);
extern s32 ui_string_get(s32 a0);

extern u8 D_00228640[];
extern u8 D_0022871A;
extern u8 D_0022871B;
extern u8 D_00228880[];
extern u8 D_00228881;
extern s8 D_00228882[];
extern s8 D_00228883;
extern s8 D_00228884;
extern u8 D_00228885;
extern s8 D_00228891;
extern u8 D_00228893;
extern s8 D_00228895;
extern s8 D_00228896;
extern u8 D_00228898;

/* Renders and handles input for the single/multiplayer race mode selection menu. */
void frontend_screen_race_mode(void) {
    u32 spa4, spa8, spac;
    u8 s5 = D_0022871A;
    u32 s3 = GP32(0x120c);
    s32 fp = (s5 == 1) ? 0 : -1;
    u32 s7 = (s5 == 1) ? (s3 + 0xbe0) : (s3 + 0xc80);
    s32 s1 = 5;
    s16 d0;
    s32 s0;

    if (*(u8 *)(s3 + 6) != 0) {
        ui_select_bimg(14);
        ui_menu_init_items(s7, s1);
        *(s16 *)(s3 + 0xc4) = 0;
    }

    ui_draw_wave_background(0x800);
    ui_draw_help_banner(0, *(u32 *)(s7 + (*(u8 *)(s3 + 8) << 5) + 8), 0x21, 400, 0x24, 0x1da);

    d0 = *(s16 *)(s3 + 0xd0);
    if (d0 >= 0x1f) {
        u8 sel = *(u8 *)(s3 + 8);
        u32 p = *(u32 *)(s7 + (sel << 5) + 0xc);
        if (p != 0) {
            u32 idx = 0;
            s32 x, y;
            if (sel < 2) {
                idx = (sel == 0) ? D_00228880[s5] : (u8)D_00228882[s5];
            }
            p += idx * 8;
            x = (*(s16 *)(p + 4) * d0) >> 10;
            y = (*(s16 *)(p + 6) * d0) >> 10;
            ui_draw_info_box(x, y, *(u32 *)p);
        }
    }

    if (s1 > 0) {
        u8 *s6 = D_00228640 + s5;
        u32 s4 = s7;
        for (s0 = 0; s0 < s1; s0++) {
            u8 v1;
            s32 s2 = 0;
            ui_highlight_pulse(&spa4, &spa8, &spac, s0 == *(u8 *)(s3 + 8));
            v1 = (s0 == 0) ? s6[0x240] : s6[0x242];
            if (s5 == 2 && s0 < 2) {
                if (s0 == 0) {
                    s2 = *(s32 *)(ps2_gp + 0x1378 + (v1 << 2));
                } else {
                    s2 = *(s32 *)(ps2_gp + 0x1370 + (v1 << 2));
                }
            }
            ui_draw_menu_item(spa4, spa8, spac, s7, s0);
            if (s2 != 0) {
                ui_draw_menu_widget(spa4, spa8, spac, s4, s2);
            }
            s4 += 0x20;
        }
    }

    ui_pad_poll();

    if (*(s16 *)(s3 + 0xc4) == 1) {
        s32 str = ui_string_get(0x898);
        if (ui_dialog_prompt(0, 0, str, 0, fp) != -1) {
            *(s16 *)(s3 + 0xc4) = 0;
        }
    } else {
        u32 menu_ptr = (s5 == 1) ? (s3 + 0xbe0) : (s3 + 0xc80);
        if (ui_menu_navigate(menu_ptr, s1) == 0) {
            s0 = 0;
            if (s5 != 1) {
                if (ui_pad_button_hit(0x8000, fp, 1) != 0) {
                    s0 = -1;
                } else if (ui_pad_button_hit(0x2000, fp, 1) != 0) {
                    s0 = 1;
                }
            }
            if (s0 != 0) {
                u8 sel = *(u8 *)(s3 + 8);
                if (sel == 1) {
                    s32 v = (u8)D_00228882[s5] + s0;
                    if (v < 0) v += 2;
                    else if (v >= 2) v -= 2;
                    D_00228882[s5] = (s8)v;
                } else if (sel == 0) {
                    s32 v = D_00228880[s5] + s0;
                    if (v < 0) v += 2;
                    else if (v >= 2) v -= 2;
                    D_00228880[s5] = (u8)v;
                } else {
                    s0 = 0;
                }
                *(s8 *)(s3 + 0xc) = (s8)s0;
                if (s0 != 0) {
                    *(s16 *)(GP32(0x120c) + 0xd0) = -0x1000;
                    *(u8 *)(GP32(0x120c) + 0xd2) = 1;
                }
            }
        } else if (*(s16 *)(s3 + 4) == 0x4b0) {
            u8 sel;
            *(u8 *)(s3 + 0xa1b) = 0;
            *(u8 *)(s3 + 0xa1c) = 0;
            if (s5 == 1) {
                sel = *(u8 *)(s3 + 8);
                if (sel == 3) {
                    D_0022871B = 6;
                    *(u8 *)(s3 + 0xa1d) = 1;
                    *(u8 *)(s3 + 0xa1c) = 1;
                } else if (sel == 2) {
                    D_0022871B = 5;
                } else if (sel == 1) {
                    D_0022871B = D_00228883 + 2;
                    if (D_0022871B == 3) {
                        *(u8 *)(s3 + 0xa1b) = 1;
                    }
                } else if (sel == 0) {
                    D_0022871B = D_00228881;
                    if (D_0022871B == 0) {
                        *(u8 *)(s3 + 0xa1d) = D_00228891 - 1;
                    }
                    *(u8 *)(s3 + 0xa1c) = D_00228893;
                }
            } else {
                sel = *(u8 *)(s3 + 8);
                if (sel == 3) {
                    D_0022871B = 14;
                    *(u8 *)(s3 + 0xa1d) = 0;
                } else if (sel == 2) {
                    D_0022871B = 13;
                } else if (sel == 1) {
                    D_0022871B = D_00228884 + 10;
                } else if (sel == 0) {
                    D_0022871B = D_00228882[0] + 7;
                    if (D_0022871B == 7) {
                        *(u8 *)(s3 + 0xa1d) = D_00228895 - 2;
                    } else if (D_0022871B == 8) {
                        *(u8 *)(s3 + 0xa1d) = (D_00228896 << 1) - 2;
                    }
                    *(u8 *)(s3 + 0xa1c) = D_00228898;
                }
            }
            D_00228885 = *(u8 *)(s3 + 8);
        }
    }

    ui_pad_update_repeat();
}
