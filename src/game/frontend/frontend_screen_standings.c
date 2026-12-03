/* @orig func_00199360 0x00199360 */
#include "ps2types.h"

extern void ui_select_bimg(s32); /* func_001A0090 */
extern void ui_highlight_pulse(s32 *, s32 *, s32 *, s32); /* func_001A4800 */
extern void ui_draw_wave_background(s32); /* func_001A0180 */
extern void ui_draw_help_banner(s32, u32, s32, s32, s32, s32); /* func_001A27A0 */
extern void ui_text_select_font(s32); /* func_001A4C50 */
extern void ui_text_set_shadow(f32, f32); /* func_001A4D30 */
extern char *ui_string_get(s32); /* func_001A75A0 */
extern void ui_text_draw(s32, s32, s32, char *, s32, s32, s32); /* func_001A32F0 */
extern void ui_draw_focus_particles(f32, f32); /* func_0019D630 */
extern s32 frontend_find_cup_entry(s32); /* func_001A51F0 */
extern void ui_text_draw_time(s32, s32, s32, s32, s32, u32); /* func_001A2130 */
extern void ui_text_draw_int(s32, s32, s32, s32, s32, s32, s32); /* func_001A3C00 */
extern void ui_pad_poll(void); /* func_00188ED0 */
extern s32 ui_pad_button_hit(s32, s32, s32); /* func_00189090 */
extern void audio_play_ui_sfx(s32, s32); /* func_001AB7D0 */
extern s16 frontend_advance_state(void); /* func_00185960 */
extern s32 ui_dialog_prompt(s32, s32, char *, void *, s32); /* func_001A2240 */
extern s32 frontend_eval_unlocks(void); /* func_00186AB0 */
extern void ui_pad_update_repeat(void); /* func_00189190 */

extern u8 D_0022871A;
extern u8 D_00228640[];
extern u8 D_001EBCCF[];
extern u8 D_001EBCD0[];
extern s8 D_00228886;
extern u8 D_002288B2;
extern char *D_001EAC80[];
extern u8 D_0022AC7D;
extern s16 D_0022871E;

void frontend_screen_standings(void) {
    u8 *base;
    s32 pad_id, i, j, k, num_cars, num_teams;
    u32 tmp_sort[54];
    u8 tmp_info[64];
    s32 c0, c1, c2, tab_sel, r_col, g_col, b_col, y_lim, y_cur, car_idx, team_idx, y_draw;
    u32 sum_pts, sum_time;
    s8 rank, p_slot;
    char *name_str;

    base = (u8 *)GP32(0x120C);
    pad_id = (D_0022871A == 2) ? -1 : 0;

    if (base[6] != 0) {
        ui_select_bimg(6);
        *(u16 *)(base + 0xC4) = 0;
        *(u32 *)(base + 0xC8) = 0;
        *(u32 *)(base + 0x8E8) = 0;
        base[9] = 0;
        base[8] = 0;
        num_cars = GP8(0xA80);
        for (i = 0; i < num_cars; i++) {
            u8 *rec = D_00228640 + i * 0x18;
            u8 *inf = &GP8(0xA80) + i * 8;
            u32 pos_idx = rec[4];
            rec[0x11] += D_001EBCCF[pos_idx];
            *(s32 *)(rec + 0x14) += *(s32 *)(rec + 8);
            for (j = 0; j < 6; j++) {
                tmp_sort[pos_idx * 6 + j] = *(u32 *)(rec + 4 + j * 4);
            }
            for (j = 0; j < 8; j++) {
                base[pos_idx * 8 + 0x45A + j] = inf[1 + j];
            }
        }
        for (i = 0; i < num_cars; i++) {
            u8 *rec = D_00228640 + i * 0x18;
            u8 *inf = &GP8(0xA80) + i * 8;
            for (j = 0; j < 6; j++) {
                *(u32 *)(rec + 4 + j * 4) = tmp_sort[(i + 1) * 6 + j];
            }
            for (j = 0; j < 8; j++) {
                inf[1 + j] = base[i * 8 + 0x462 + j];
            }
        }
        if (D_00228886 != 0) {
            num_teams = (s32)(u32)GP8(0xA80) >> 1;
            for (i = 0; i < num_teams; i++) {
                k = 0;
                for (j = 0; j < (s32)(u32)GP8(0xA80); j++) {
                    if ((&GP8(0xA80))[j * 8 + 4] == i) {
                        base[i * 3 + 0xA0F + k] = (u8)j;
                        k++;
                    }
                }
            }
        }
        if (D_00228886 == 0) {
            num_cars = GP8(0xA80);
            for (i = 0; i < num_cars; i++) {
                u8 *rec_i = D_00228640 + i * 0x18;
                rank = (s8)(num_cars - 1);
                for (j = 0; j < num_cars; j++) {
                    if (j != i) {
                        u8 *rec_j = D_00228640 + j * 0x18;
                        if (rec_j[0x11] < rec_i[0x11] ||
                            (rec_i[0x11] == rec_j[0x11] && *(u32 *)(rec_i + 0x14) < *(u32 *)(rec_j + 0x14)) ||
                            (rec_i[0x11] == rec_j[0x11] && *(s32 *)(rec_i + 0x14) == *(s32 *)(rec_j + 0x14) && i < j)) {
                            rank--;
                        }
                    }
                }
                rec_i[4] = (u8)rank;
            }
        } else {
            num_teams = (s32)(u32)GP8(0xA80) >> 1;
            for (i = 0; i < num_teams; i++) {
                rank = 3;
                for (j = 0; j < num_teams; j++) {
                    if (j != i) {
                        s32 i0 = (s8)base[i * 3 + 0xA0F] * 0x18;
                        s32 i1 = (s8)base[i * 3 + 0xA10] * 0x18;
                        s32 j0 = (s8)base[j * 3 + 0xA0F] * 0x18;
                        s32 j1 = (s8)base[j * 3 + 0xA10] * 0x18;
                        u32 pts_i = (u32)D_00228640[i0 + 0x11] + (u32)D_00228640[i1 + 0x11];
                        u32 pts_j = (u32)D_00228640[j0 + 0x11] + (u32)D_00228640[j1 + 0x11];
                        u32 tm_i = *(u32 *)(D_00228640 + i0 + 0x14) + *(u32 *)(D_00228640 + i1 + 0x14);
                        u32 tm_j = *(u32 *)(D_00228640 + j0 + 0x14) + *(u32 *)(D_00228640 + j1 + 0x14);
                        if (pts_j < pts_i || (pts_i == pts_j && tm_i < tm_j) || (pts_i == pts_j && tm_i == tm_j && i < j)) {
                            rank--;
                        }
                    }
                }
                base[i * 3 + 0xA11] = (u8)rank;
            }
            for (i = 0; i < num_teams; i++) {
                s32 i0 = (s8)base[i * 3 + 0xA0F] * 0x18;
                s32 i1 = (s8)base[i * 3 + 0xA10] * 0x18;
                s32 best = 0;
                if (D_00228640[i0 + 0x11] < D_00228640[i1 + 0x11] ||
                    (D_00228640[i0 + 0x11] == D_00228640[i1 + 0x11] && *(u32 *)(D_00228640 + i1 + 0x14) < *(u32 *)(D_00228640 + i0 + 0x14))) {
                    best = 1;
                }
                D_00228640[(s8)base[i * 3 + best + 0xA0F] * 0x18 + 4] = base[i * 3 + 0xA11] * 2;
                D_00228640[(s8)base[i * 3 + (best == 0) + 0xA0F] * 0x18 + 4] = base[i * 3 + 0xA11] * 2 + 1;
            }
        }
        *(u16 *)(base + 0x968) = 6;
    }

    ui_highlight_pulse(&c0, &c1, &c2, 1);
    ui_draw_wave_background(0x800);
    ui_draw_help_banner(0, GP32(0x13D8), 0x21, 400, 0x24, 0x1DA);
    ui_text_select_font(3);
    ui_text_set_shadow(3.0f, 0.75f);
    ui_text_draw(0xF0, 0xF0, 0xF0, ui_string_get(D_002288B2 + 0x13D8), 0xFF, 0x2B, 1);
    ui_draw_focus_particles(82.0f, (f32)*(s32 *)(base + 0x8E8) * 24.0f + 95.0f);
    ui_text_select_font(1);
    ui_text_set_shadow(2.0f, 0.95f);

    tab_sel = *(s32 *)(base + 0x8E8);
    r_col = (tab_sel == 0) ? (c0 * 2 + 0xB4) : 200;
    g_col = (tab_sel == 0) ? (c1 * 2 + 0xB4) : 200;
    b_col = (tab_sel == 0) ? 0x0F : 200;
    ui_text_draw(r_col, g_col, b_col, ui_string_get(0xA3B), 0x57, 0x57, 0);

    tab_sel = *(s32 *)(base + 0x8E8);
    r_col = (tab_sel == 1) ? (c0 * 2 + 0xB4) : 200;
    g_col = (tab_sel == 1) ? (c1 * 2 + 0xB4) : 200;
    b_col = (tab_sel == 1) ? 0x0F : 200;
    ui_text_draw(r_col, g_col, b_col, ui_string_get(0xA3C), 0x57, 0x6F, 0);

    y_lim = *(s16 *)(base + 0x968) + 0x42;
    ui_text_set_shadow(1.0f, 1.0f);
    y_cur = 0xAD;
    sum_pts = 0;
    sum_time = 0;

    if (*(s32 *)(base + 0x8E8) == 0) {
        for (i = 0; i < (s32)(u32)GP8(0xA80); i++) {
            car_idx = 0;
            while (car_idx < (s32)(u32)GP8(0xA80) && D_00228640[car_idx * 0x18 + 4] != i) {
                car_idx++;
            }
            team_idx = i >> 1;
            y_draw = y_cur;
            if (D_00228886 != 0) {
                y_draw = team_idx * 0x31 + 0xB4 + ((i == (team_idx << 1)) ? -9 : 9);
            }
            if (y_draw + 9 >= y_lim) break;

            c2 = 5;
            if ((&GP8(0xA84))[car_idx * 8] == (&GP8(0xA84))[frontend_find_cup_entry(0) * 8]) {
                c0 = 200; c1 = 200;
            } else if (D_0022871A == 2 && (&GP8(0xA84))[car_idx * 8] == (&GP8(0xA84))[frontend_find_cup_entry(1) * 8]) {
                c0 = 0xE0; c1 = 0x70;
            } else {
                c0 = 0xE6; c1 = 0xE6; c2 = 0xE6;
            }

            ui_text_select_font(4);
            p_slot = (s8)(&GP8(0xA81))[car_idx * 8];
            if (p_slot == -1) {
                name_str = D_001EAC80[(&GP8(0xA82))[car_idx * 8] * 7];
            } else {
                name_str = (char *)(D_00228640 + p_slot * 11 + 0xC4);
            }
            ui_text_draw(c0, c1, c2, name_str, 0x58, y_draw - 3, 0);
            ui_text_select_font(0);

            if (D_00228886 == 0) {
                ui_text_draw_time(c0, c1, c2, 0x104, y_draw, *(u32 *)(D_00228640 + car_idx * 0x18 + 0x14));
                u8 pts = D_00228640[car_idx * 0x18 + 0x11];
                ui_text_draw_int(c0, c1, c2, pts, ((pts > 9) ? 0 : 3) + 0x186, y_draw, 0);
                ui_text_select_font(0);
                ui_text_draw_int(c0, c1, c2, i + 1, 0x38, y_draw - 3, 2);
            } else {
                if (i == (team_idx << 1)) {
                    sum_pts = D_00228640[car_idx * 0x18 + 0x11];
                    sum_time = *(u32 *)(D_00228640 + car_idx * 0x18 + 0x14);
                } else {
                    sum_time += *(u32 *)(D_00228640 + car_idx * 0x18 + 0x14);
                    sum_pts += D_00228640[car_idx * 0x18 + 0x11];
                    ui_text_draw_time(c0, c1, c2, 0x104, team_idx * 0x31 + 0xB3, sum_time);
                    ui_text_select_font(4);
                    ui_text_draw_int(c0, c1, c2, sum_pts, (((s32)sum_pts < 10) ? 3 : -1) + 0x186, team_idx * 0x31 + 0xB0, 0);
                    ui_text_select_font(0);
                    ui_text_draw_int(c0, c1, c2, team_idx + 1, 0x38, team_idx * 0x31 + 0xB0, 2);
                }
            }
            y_cur += 0x16;
        }
    } else {
        y_draw = 0xAA;
        y_cur = 0xAD;
        for (i = 0; i < (s32)(u32)GP8(0xA80) && (0xB6 + i * 0x16) < y_lim; i++) {
            c2 = 5;
            if ((&GP8(0xA84))[i * 8] == (&GP8(0xA84))[frontend_find_cup_entry(0) * 8]) {
                c0 = 200; c1 = 200;
            } else if (D_0022871A == 2 && (&GP8(0xA84))[i * 8] == (&GP8(0xA84))[frontend_find_cup_entry(1) * 8]) {
                c0 = 0xE0; c1 = 0x70;
            } else {
                c0 = 0xE6; c1 = 0xE6; c2 = 0xE6;
            }
            ui_text_select_font(0);
            ui_text_draw_int(c0, c1, c2, i + 1, 0x38, y_draw, 2);
            ui_text_select_font(4);
            p_slot = (s8)(&GP8(0xA81))[i * 8];
            if (p_slot == -1) {
                name_str = D_001EAC80[(&GP8(0xA82))[i * 8] * 7];
            } else {
                name_str = (char *)(D_00228640 + p_slot * 11 + 0xC4);
            }
            ui_text_draw(c0, c1, c2, name_str, 0x58, y_draw, 0);
            ui_text_select_font(0);
            ui_text_draw_time(c0, c1, c2, 0x104, y_cur, *(u32 *)(D_00228640 + i * 0x18 + 8));
            u8 pts = D_001EBCD0[i];
            ui_text_draw_int(c0, c1, c2, pts, ((pts > 9) ? 0 : 3) + 0x186, y_cur, 0);
            y_draw += 0x16;
            y_cur += 0x16;
        }
    }

    ui_text_set_shadow(0.0f, 0.0f);
    ui_pad_poll();
    if (*(s16 *)(base + 0xC4) == 0) {
        if (ui_pad_button_hit(0x40, pad_id, 1) == 0) {
            if (ui_pad_button_hit(0x10, pad_id, 1) == 0) {
                if (ui_pad_button_hit(0x1000, pad_id, 1) != 0 || ui_pad_button_hit(0x4000, pad_id, 1) != 0) {
                    *(s32 *)(base + 0x8E8) = (*(s32 *)(base + 0x8E8) == 0);
                    base[8] = (base[9] == 0);
                }
            } else {
                *(u16 *)(base + 0xC4) = 1;
                D_0022AC7D = 0;
                audio_play_ui_sfx(0x48, -1);
            }
        } else {
            *(s32 *)(base + 0xC8) = frontend_advance_state();
            if (*(s32 *)(base + 0xC8) == 100 && D_0022871E != 0) {
                *(u16 *)(base + 4) = 100;
            } else {
                *(u16 *)(base + 4) = 0;
            }
        }
    } else {
        k = ui_dialog_prompt(0, 0x4F, ui_string_get(0xA28), &D_0022AC7D, pad_id);
        if (k != -1) {
            if (k != 0) {
                if (frontend_eval_unlocks() == 0) {
                    *(u16 *)(base + 4) = 100;
                    if (D_0022871E != 0) {
                        base[0xD3] = 1;
                    }
                } else {
                    *(u16 *)(base + 4) = 0x708;
                }
            }
            *(u16 *)(base + 0xC4) = 0;
        }
    }

    ui_pad_update_repeat();
    if (*(s16 *)(base + 0x968) < 300) {
        *(s16 *)(base + 0x968) += (s16)GP16(0xBC4);
        if (*(s16 *)(base + 0x968) > 300) {
            *(s16 *)(base + 0x968) = 300;
        }
    }

    if (base[7] != 0 && *(s16 *)(base + 4) != 100 && *(s16 *)(base + 4) != 0x708 && *(s16 *)(base + 4) != 800) {
        num_cars = GP8(0xA80);
        for (i = 0; i < num_cars; i++) {
            u8 *rec = D_00228640 + i * 0x18;
            u8 *inf = &GP8(0xA80) + i * 8;
            u32 pos_idx = rec[4];
            for (j = 0; j < 6; j++) {
                tmp_sort[pos_idx * 6 + j] = *(u32 *)(rec + 4 + j * 4);
            }
            for (j = 0; j < 8; j++) {
                tmp_info[pos_idx * 8 + j] = inf[1 + j];
            }
        }
        for (i = 0; i < num_cars; i++) {
            u8 *rec = D_00228640 + i * 0x18;
            u8 *inf = &GP8(0xA80) + i * 8;
            for (j = 0; j < 6; j++) {
                *(u32 *)(rec + 4 + j * 4) = tmp_sort[i * 6 + j];
            }
            for (j = 0; j < 8; j++) {
                inf[1 + j] = tmp_info[i * 8 + j];
            }
        }
        *(u16 *)(base + 4) = *(u16 *)(base + 0xC8);
    }
}
