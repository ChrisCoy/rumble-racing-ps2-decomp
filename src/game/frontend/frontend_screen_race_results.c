/* @orig func_001971E0 0x001971E0 */
#include "ps2types.h"

extern void ui_select_bimg(s32); /* func_001A0090 */
extern void strcpy(char *, char *); /* func_0011AF44 */
extern void ui_draw_wave_background(s32); /* func_001A0180 */
extern void ui_draw_help_banner(s32, u32, s32, s32, s32, s32); /* func_001A27A0 */
extern void ui_text_select_font(s32); /* func_001A4C50 */
extern void ui_text_set_shadow(f32, f32); /* func_001A4D30 */
extern void ui_text_draw(s32, s32, s32, char *, s32, s32, s32); /* func_001A32F0 */
extern char *ui_string_get(s32); /* func_001A75A0 */
extern void ui_highlight_pulse(s32 *, s32 *, s32 *, s32); /* func_001A4800 */
extern void ui_text_draw_int(s32, s32, s32, s32, s32, s32, s32); /* func_001A3C00 */
extern void ui_text_draw_time(s32, s32, s32, s32, s32, u32); /* func_001A2130 */
extern void text_set_advance_scale(f32); /* func_0012B870 */
extern void text_set_scale_xy(f32, f32); /* func_0012B880 */
extern void ui_pad_poll(void); /* func_00188ED0 */
extern s32 ui_pad_button_hit(s32, s32, s32); /* func_00189090 */
extern u16 frontend_advance_state(void); /* func_00185960 */
extern void ui_pad_update_repeat(void); /* func_00189190 */

extern u8 D_0022871A;
extern u8 D_00228888;
extern u8 D_002288B0;
extern u8 D_002288B1;
extern u8 D_00228640[];
extern char D_001E8C20[];

void frontend_screen_race_results(void) {
    u8 *base;
    s32 pad_id, i, off10, off14, y_lim, y_cur, y_txt, y_num, y_dash, y_rk;
    s32 c0, c1, c2;
    u8 *p_rec, *t_rec;
    s8 rk;

    base = (u8 *)GP32(0x120C);
    pad_id = (D_0022871A == 2) ? -1 : 0;

    if (base[6] != 0) {
        ui_select_bimg((D_00228888 == 0) ? 3 : 0x17);
        *(u16 *)(base + 0xC4) = 0xFFFF;
        base[0xA0E] = 0xFF;
        base[0xA0D] = 0xFF;
        base[0xA0C] = 0xFF;
        for (i = 0; i < 2; i++) {
            p_rec = D_00228640 + i * 0x0B;
            if ((s8)p_rec[0xCE] > 0x62) {
                t_rec = D_00228640 + ((u32)D_002288B1 * 11) * 0x10 + ((u32)D_002288B0 * 11) * 0x20 + 0x31C;
                strcpy((char *)t_rec, (char *)(p_rec + 0xC4));
                p_rec[0xCE] -= 100;
                base[0xA0E] = (u8)i;
            }
            rk = (s8)p_rec[0xCE];
            if (rk >= 0) {
                if (D_00228888 == 0) {
                    t_rec = D_00228640 + rk * 0x10 + ((u32)D_002288B1 * 11) * 0x10 + ((u32)D_002288B0 * 11) * 0x20 + 0x27C;
                    strcpy((char *)t_rec, (char *)(p_rec + 0xC4));
                } else {
                    t_rec = D_00228640 + rk * 0x14 + (u32)D_002288B1 * 200 + (u32)D_002288B0 * 400 + 0xD7C;
                    strcpy((char *)t_rec, (char *)(p_rec + 0xC4));
                }
                base[i + 0xA0C] = p_rec[0xCE];
            }
        }
        *(u16 *)(base + 0x968) = 6;
    }

    ui_draw_wave_background(0x800);
    if (*(s16 *)(base + 2) == 0x514) {
        ui_draw_help_banner(0, GP32(0x13BC), 0x21, 400, 0x24, 0x1DA);
    } else {
        ui_draw_help_banner(0, GP32(0x13D4), 0x21, 400, 0x24, 0x1DA);
    }

    ui_text_select_font(3);
    ui_text_set_shadow(2.0f, 0.75f);
    ui_text_draw(0xE6, 0xE6, 0xE6, *(char **)(base + (u32)D_002288B1 * 0x10 + (u32)D_002288B0 * 0x20 + 0x7CC), 0xFF, 0x25, 1);
    ui_text_select_font(1);

    if (D_00228888 == 0) {
        ui_text_draw(0xE0, 0xE0, 10, ui_string_get(0xA37), 0x4F, 0x68, 0);
        ui_text_draw(0xE0, 0xE0, 10, ui_string_get(0xA38), 0xE0, 0x68, 0);
        ui_text_draw(0xE0, 0xE0, 10, ui_string_get(0xA39), 0x169, 0x68, 0);
        ui_text_select_font(0);
        ui_text_draw(0xE0, 0xE0, 10, ui_string_get(0xA3A), 0x4F, 0x14C, 0);
    } else {
        ui_text_draw(0xE0, 0xE0, 10, ui_string_get(0xA37), 0x7F, 0x68, 0);
        ui_text_draw(0xE0, 0xE0, 10, ui_string_get(0xA3D), 0x136, 0x68, 0);
    }

    y_lim = *(s16 *)(base + 0x968) + 0x42;
    ui_text_set_shadow(1.0f, 1.0f);

    y_cur = 0x8B;
    y_txt = 0x7F;
    y_num = 0x82;
    y_dash = 0x81;
    y_rk = 0x80;
    off14 = 0;
    off10 = 0;

    for (i = 0; i < 10; i++) {
        if (y_cur >= y_lim) break;

        if (i == (s8)base[0xA0C]) {
            ui_highlight_pulse(&c0, &c1, &c2, 2);
            c0 = c0 * 3 + 200;
            c1 = c1 * 3 + 200;
            c2 = 0x32;
        } else if (i == (s8)base[0xA0D]) {
            ui_highlight_pulse(&c0, &c1, &c2, 2);
            c0 = c0 * 3 + 0xE0;
            c1 = c1 * 2 + 0x70;
            c2 = 5;
        } else {
            c0 = 0xE6;
            c1 = 0xE6;
            c2 = 0xE6;
        }

        if (D_00228888 == 0) {
            ui_text_select_font(0);
            ui_text_draw_int(c0, c1, c2, i + 1, 0x30, y_txt, 2);
            t_rec = D_00228640 + off10 + ((u32)D_002288B1 * 11) * 0x10 + ((u32)D_002288B0 * 11) * 0x20;
            if (*(s32 *)(t_rec + 0x288) == 0) {
                ui_text_select_font(0);
                ui_text_draw(0xE6, 0xE6, 0xE6, D_001E8C20, 0x52, y_dash, 0);
                ui_text_draw(0xE6, 0xE6, 0xE6, D_001E8C20, 0xE3, y_dash, 0);
                ui_text_draw(0xE6, 0xE6, 0xE6, D_001E8C20, 0x16C, y_dash, 0);
            } else {
                ui_text_draw(c0, c1, c2, (char *)(t_rec + 0x27C), 0x50, y_txt, 0);
                ui_text_select_font(0);
                ui_text_draw_time(c0, c1, c2, 0xE1, y_num, *(u16 *)(t_rec + 0x286));
                ui_text_draw_time(c0, c1, c2, 0x16A, y_num, *(u32 *)(t_rec + 0x288));
            }
        } else {
            ui_text_select_font(0);
            ui_text_draw_int(c0, c1, c2, i + 1, 0x60, y_rk, 2);
            text_set_advance_scale(1.15f);
            text_set_scale_xy(1.1f, GPF32(-0x5D40) * 1.1f);
            t_rec = D_00228640 + off14 + (u32)D_002288B1 * 200 + (u32)D_002288B0 * 400;
            if (*(s32 *)(t_rec + 0xD88) < 0) {
                ui_text_select_font(0);
                ui_text_draw(0xE6, 0xE6, 0xE6, D_001E8C20, 0x82, y_dash, 0);
                ui_text_draw(0xE6, 0xE6, 0xE6, D_001E8C20, 0x158, y_dash, 0);
            } else {
                ui_text_draw(c0, c1, c2, (char *)(t_rec + 0xD7C), 0x80, y_txt, 0);
                ui_text_draw_int(c0, c1, c2, *(s32 *)(t_rec + 0xD88), 0x161, y_num, 1);
            }
        }

        off14 += 0x14;
        y_txt += 0x13;
        y_cur += 0x13;
        y_num += 0x13;
        y_dash += 0x13;
        y_rk += 0x13;
        off10 += 0x10;
    }

    if (D_00228888 == 0 && y_lim > 0x16E) {
        if ((s8)base[0xA0E] == 0) {
            ui_highlight_pulse(&c0, &c1, &c2, 2);
            c0 = c0 * 3 + 200;
            c1 = c1 * 3 + 200;
            c2 = 0x32;
        } else if ((s8)base[0xA0E] == 1) {
            ui_highlight_pulse(&c0, &c1, &c2, 2);
            c0 = c0 * 3 + 0xE0;
            c1 = c1 * 2 + 0x70;
            c2 = 5;
        } else {
            c2 = 0xF5;
            c1 = 0xF5;
            c0 = 0xF5;
        }
        ui_text_select_font(0);
        t_rec = D_00228640 + ((u32)D_002288B1 * 11) * 0x10 + ((u32)D_002288B0 * 11) * 0x20;
        if (*(s32 *)(t_rec + 0x328) == 0) {
            ui_text_draw(0xE6, 0xE6, 0xE6, D_001E8C20, 0x52, 0x164, 0);
            ui_text_draw(0xE6, 0xE6, 0xE6, D_001E8C20, 0xE3, 0x164, 0);
            ui_text_draw(0xE6, 0xE6, 0xE6, D_001E8C20, 0x16C, 0x164, 0);
        } else {
            ui_text_draw(c0, c1, c2, (char *)(t_rec + 0x31C), 0x50, 0x162, 0);
            ui_text_draw_time(c0, c1, c2, 0xE1, 0x165, *(u16 *)(t_rec + 0x326));
            ui_text_draw_time(c0, c1, c2, 0x16A, 0x165, *(u32 *)(t_rec + 0x328));
        }
    }

    ui_text_set_shadow(0.0f, 0.0f);
    ui_pad_poll();
    if (ui_pad_button_hit(0x40, pad_id, 1) == 0) {
        if (ui_pad_button_hit(0x10, pad_id, 1) != 0 && *(s16 *)(base + 2) == 0x514) {
            *(u16 *)(base + 4) = 0x514;
        }
    } else if (*(s16 *)(base + 2) != 0x514) {
        *(u16 *)(base + 4) = frontend_advance_state();
    }
    ui_pad_update_repeat();

    if (*(s16 *)(base + 0x968) < 0x168) {
        *(s16 *)(base + 0x968) += (s16)GP16(0xBC4);
        if (*(s16 *)(base + 0x968) > 0x168) {
            *(s16 *)(base + 0x968) = 0x168;
        }
    }
}
