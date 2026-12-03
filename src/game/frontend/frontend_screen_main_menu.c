/* @orig func_001898F0 0x001898F0 */
#include "ps2types.h"

extern s32 pad_get_type(s32 a0); /* func_00123160 */
extern void ui_pad_poll(void); /* func_00188ED0 */
extern s32 ui_pad_button_hit(s32 a0, s32 a1, s32 a2); /* func_00189090 */
extern void ui_pad_update_repeat(void); /* func_00189190 */
extern void ui_draw_menu_item(s32 sel_x, s32 sel_y, s32 sel_z, void *items, s32 index); /* func_0019BA90 */
extern void ui_draw_menu_widget(s32 a0, s32 a1, s32 a2, s32 a3, const char *a4); /* func_0019BE70 */
extern void ui_draw_info_box(s32 a0, s32 a1, u32 a2); /* func_0019D4D0 */
extern s32 ui_menu_navigate(u32 a0, s32 a1); /* func_0019F880 */
extern void ui_menu_init_items(u32 a0, s32 a1); /* func_0019FA20 */
extern void ui_select_bimg(u32 a0); /* func_001A0090 */
extern void ui_draw_wave_background(s32 a0); /* func_001A0180 */
extern s32 ui_dialog_prompt(s32 a0, s32 a1, s32 a2, s32 a3, s32 a4); /* func_001A2240 */
extern void ui_draw_help_banner(s32 arg0, const char *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5); /* func_001A27A0 */
extern void ui_highlight_pulse(u32 *a0, u32 *a1, u32 *a2, s32 a3); /* func_001A4800 */
extern void ui_text_select_font(s32 a0); /* func_001A4C50 */
extern s32 ui_string_get(s32 a0); /* func_001A75A0 */
extern void audio_play_ui_sfx(s32 a0, s32 a1); /* func_001AB7D0 */

extern u8 D_0022871A;
extern u8 D_00228874;
extern u8 D_00228875;
extern u8 D_00228876;
extern u8 D_00228888;

/* Updates and renders the main menu / options screen items and handles input selection. */
void frontend_screen_main_menu(void) {
    u32 sp44, sp48, sp4c;
    u32 s2 = GP32(0x120c);
    s16 d0;
    s32 i;
    u32 s1;

    if (*(u8 *)(s2 + 6) != 0) {
        ui_select_bimg(*(u32 *)(s2 + 0x14));
        ui_menu_init_items(s2 + 0xb00, 7);
        *(s16 *)(s2 + 0xc4) = 0;
        *(s16 *)(s2 + 0xa) = 300;
        D_0022871A = 2;
        D_00228888 = 0;
    }

    ui_draw_wave_background(0x800);
    ui_draw_help_banner(0, *(const char **)(s2 + (*(u8 *)(s2 + 8) << 5) + 0xb08), 0x21, 400, 0x24, 0x1da);

    d0 = *(s16 *)(s2 + 0xd0);
    if (d0 >= 0x1f) {
        u32 *p = *(u32 **)(s2 + (*(u8 *)(s2 + 8) << 5) + 0xb0c);
        if (p != 0) {
            s32 x = (*(s16 *)((u8 *)p + 4) * d0) >> 10;
            s32 y = (*(s16 *)((u8 *)p + 6) * d0) >> 10;
            ui_draw_info_box(x, y, *p);
        }
    }

    ui_text_select_font(1);
    i = 0;
    s1 = s2;
    do {
        s32 val = 0;
        ui_highlight_pulse(&sp44, &sp48, &sp4c, i == *(u8 *)(s2 + 8));
        ui_draw_menu_item(sp44, sp48, sp4c, (void *)(s2 + 0xb00), i);
        if (i != 4) {
            if (i == 3) {
                val = *(s32 *)(ps2_gp + 0x1388 + (D_00228876 << 2));
            } else if (i == 2) {
                val = *(s32 *)(ps2_gp + 0x1390 + (D_00228875 << 2));
            }
        }
        if (val != 0) {
            ui_draw_menu_widget(sp44, sp48, sp4c, s1 + 0xb00, (const char *)val);
        }
        i++;
        s1 += 0x20;
    } while (i < 7);

    ui_text_select_font(1);
    ui_pad_poll();

    if (*(s16 *)(s2 + 0xc4) == 1) {
        s32 str = ui_string_get(0xaf0);
        if (ui_dialog_prompt(0, 100, str, 0, -1) != -1) {
            *(s16 *)(s2 + 0xc4) = 0;
        }
    }

    if (*(s16 *)(s2 + 0xc4) == 2) {
        s32 str = ui_string_get(0xaf1);
        if (ui_dialog_prompt(0, 100, str, 0, -1) != -1) {
            *(s16 *)(s2 + 0xc4) = 0;
        }
    } else if (ui_menu_navigate(s2 + 0xb00, 7) == 0) {
        s32 dir = 0;
        if (ui_pad_button_hit(0x8000, -1, 1) != 0) {
            dir = -1;
        } else if (ui_pad_button_hit(0x2000, -1, 1) != 0) {
            dir = 1;
        }

        if (dir != 0) {
            u8 sel = *(u8 *)(s2 + 8);
            if (sel == 3) {
                s32 v = D_00228876 + dir;
                if (v < 0) {
                    v += 2;
                } else if (v >= 2) {
                    v -= 2;
                }
                D_00228876 = (u8)v;
            } else if (sel == 2) {
                s32 v = D_00228875 + dir;
                if (v < 0) {
                    v += 3;
                } else if (v >= 3) {
                    v -= 3;
                }
                D_00228875 = (u8)v;
            } else {
                dir = 0;
            }
            *(s8 *)(s2 + 0xc) = (s8)dir;
        }
    } else if (*(s16 *)(s2 + 4) == 200) {
        u8 sel = *(u8 *)(s2 + 8);
        if (sel == 0) {
            if (*(s8 *)(s2 + 0xf8) != 0) {
                audio_play_ui_sfx(0x4c, -1);
                *(s16 *)(s2 + 0xc4) = 1;
                *(s16 *)(s2 + 4) = -1;
            } else {
                D_0022871A = 1;
                D_00228874 = 0;
            }
        } else if (sel == 1) {
            if (pad_get_type(0) < 2 || pad_get_type(1) < 2) {
                audio_play_ui_sfx(0x4c, -1);
                *(s16 *)(s2 + 0xc4) = 2;
                *(s16 *)(s2 + 4) = -1;
            } else {
                D_0022871A = 2;
                D_00228874 = 1;
            }
        }
    }

    ui_pad_update_repeat();
}
