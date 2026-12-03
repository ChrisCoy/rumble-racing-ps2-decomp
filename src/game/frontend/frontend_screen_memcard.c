/* @orig func_0018DA30 0x0018DA30 */
#include "ps2types.h"

extern void ui_select_bimg(s32);
extern void memcard_request_rescan(void);
extern s32 memcard_ui_poll_state(void);
extern void ui_draw_wave_background(s32);
extern void ui_draw_help_banner(s32, s32, s32, s32, s32, s32);
extern void ui_highlight_pulse(s32 *, s32 *, s32 *, s32);
extern void ui_draw_menu_item(s32, s32, s32, void *, u32);
extern void ui_draw_rect(s32, s32, s32, s32, s32, s32, s32, s32);
extern void ui_text_select_font(s32);
extern void text_set_advance_scale(f32);
extern char *ui_string_get(s32);
extern void ui_text_draw(s32, s32, s32, char *, s32, s32, s32);
extern void ui_draw_line(s32, s32, s32, s32, s32, s32, s32, s32, s32);
extern void ui_draw_frame_border(s32, s32, s32, s32, s32, s32, s32, s32);
extern void strcpy(char *, char *);
extern void ui_text_set_shadow(f32, f32);
extern u32 strlen(char *);
extern s32 ui_text_draw_wrapped(s32, s32, s32, char *, s32, s32, s32, s32, s32);
extern void ui_draw_box_outline(s32, s32, s32, s32, s32, s32, s32, s32, s32);
extern void ui_pad_poll(void);
extern s32 ui_dialog_prompt(s32, s32, char *, void *, s32);
extern u32 memcard_format(u32, u32);
extern void memcard_ui_update_dialogs(s32 arg0);
extern void ui_menu_navigate(void *, s32);
extern void ui_pad_update_repeat(void);

extern u32 D_0022AC80;
extern s8 D_0022AC7E;
extern s8 D_0022B1DB;
extern u8 D_0022B1DA;
extern s8 D_0022B1D9;
extern u32 D_0022B1C8;
extern s32 D_0022B1C4;
extern s8 D_0022B1CC;
extern s8 D_0022B1D8;
extern s8 D_0022B1CD;
extern u8 D_0022871A;
extern s16 D_0022871E;
extern s8 D_00228720;
extern u8 D_0022AC7D;

void frontend_screen_memcard(void) {
    u8 *base;
    s32 pad_id, st, min_idx, can_act, flag_a, flag_b;
    s32 off, c0, c1, c2, code, prog, i;
    u32 idx;
    char msg_buf[36];

    base = (u8 *)GP32(0x120C);
    if (base[6] != 0) {
        ui_select_bimg(0xC);
        *(u16 *)(base + 0xC4) = 0;
        *(u16 *)(base + 0x968) = 0;
        base[8] = 2;
        base[9] = 2;
        D_0022AC80 = 0xFFFFFFFF;
        D_0022AC7E = 2;
        D_0022B1DB = 0;
        D_0022B1DA = 0;
        D_0022B1D9 = 0;
        D_0022B1C8 = 0;
        D_0022B1C4 = 0;
        D_0022B1CC = 0;
        memcard_request_rescan();
    }

    pad_id = (D_0022871A == 1) ? 0 : -1;
    st = memcard_ui_poll_state();
    min_idx = 2;
    if (st == 0 && D_0022B1D9 == 0 && D_0022B1CC == 1) {
        min_idx = 1;
        if (D_0022B1D8 == 1) {
            min_idx = 0;
        }
    }

    can_act = 1;
    flag_b = 0;
    flag_a = 1;
    if (D_0022B1D9 != 0 && D_0022B1D9 != 3 && D_0022B1D9 != 4) {
        flag_a = 0;
    }
    if (flag_a && D_0022B1CC != -2) {
        flag_b = 1;
    }
    if (!flag_b && D_0022B1CC != 0) {
        can_act = 0;
    }
    can_act = (can_act && D_0022B1C4 != 2);

    ui_draw_wave_background(20000);
    off = 0;
    if (D_0022871E != 0 && D_00228720 == 0) {
        off = 0x13;
    }
    ui_draw_help_banner(0, *(s32 *)(base + (u32)base[8] * 0x20 + 0xF88) + off, 0x21, 400, 0x24, 0x1DA);

    for (idx = 0; (s32)idx < 3; idx++) {
        if ((s32)idx < min_idx) {
            c2 = -1;
            c1 = -1;
            c0 = -1;
            if (idx == base[8]) {
                base[8] += 1;
                base[9] = base[8];
            }
        } else {
            ui_highlight_pulse(&c0, &c1, &c2, can_act && (idx == base[8]));
        }
        ui_draw_menu_item(c0, c1, c2, base + 0xF80, idx);
    }

    ui_draw_rect(100, 100, 100, 0xC9, 0x83, 400, 0xE3, -0xB5);
    ui_draw_rect(0, 0, 0, 0xC9, 0x83, 0x190, 0x96, 0);
    ui_text_select_font(0);
    text_set_advance_scale(1.05f);
    ui_text_draw(0xE0, 0xE0, 10, ui_string_get(0x964), 299, 0x84, 1);
    ui_draw_line(0x6E, 0x6E, 0x78, 0xC9, 0x95, 400, 0x95, 1, 0);
    ui_text_select_font(0);
    ui_draw_frame_border(0, 0, 0, 0xC8, 0x82, 0x190, 0xE3, 1);

    if (GP16(0x1304) == 0 && *(s16 *)(base + 0x968) == 0) {
        if (D_0022B1CC == -1 || (D_0022B1CC == 0 && D_0022B1C4 == 1)) {
            strcpy(msg_buf, ui_string_get(0x966));
        } else if (D_0022B1CC == -2) {
            strcpy(msg_buf, ui_string_get(0x968));
        } else if (D_0022B1CC == 1) {
            code = D_0022B1D9;
            if (code == 0 && D_0022B1DB < -1) {
                code = D_0022B1DB;
            }
            goto decode_msg;
        } else if (D_0022B1C4 == 2) {
            strcpy(msg_buf, ui_string_get(0x967));
        } else if (D_0022B1D9 == -3) {
            strcpy(msg_buf, ui_string_get(0x96C));
        } else if (D_0022B1D9 == -4) {
            strcpy(msg_buf, ui_string_get(0x96D));
        } else if (D_0022B1D9 == -10) {
            strcpy(msg_buf, ui_string_get(0x96B));
        } else if (D_0022B1D9 == -2) {
            strcpy(msg_buf, ui_string_get(0x974));
        } else if (D_0022B1D9 == 0 && (D_0022B1DB == -3 || D_0022B1DB == -4)) {
            code = D_0022B1DB;
decode_msg:
            switch (code) {
            case 0:
            case 3:
            case 4:
                strcpy(msg_buf, ui_string_get(0x975));
                break;
            case 1:
                strcpy(msg_buf, ui_string_get(0x969));
                *(u16 *)(base + 0xC4) = 2;
                break;
            case 2:
                strcpy(msg_buf, ui_string_get(0x96A));
                *(u16 *)(base + 0xC4) = 2;
                break;
            case -10:
                strcpy(msg_buf, ui_string_get(0x973));
                break;
            case -9:
                strcpy(msg_buf, ui_string_get(0x972));
                break;
            case -8:
                strcpy(msg_buf, ui_string_get(0x971));
                break;
            case -7:
                strcpy(msg_buf, ui_string_get(0x970));
                break;
            case -6:
                strcpy(msg_buf, ui_string_get(0x96F));
                break;
            case -5:
                strcpy(msg_buf, ui_string_get(0x96E));
                break;
            case -4:
                strcpy(msg_buf, ui_string_get(0x96D));
                break;
            case -3:
                strcpy(msg_buf, ui_string_get(0x96C));
                break;
            case -2:
                strcpy(msg_buf, ui_string_get(0x974));
                break;
            case -1:
                strcpy(msg_buf, ui_string_get(0x967));
                break;
            }
        } else if (D_0022AC7E == 0) {
            strcpy(msg_buf, ui_string_get(0x965));
        } else {
            msg_buf[0] = 0;
        }

        ui_text_select_font(4);
        ui_text_set_shadow(2.0f, 1.0f);
        off = (strlen(msg_buf) < 0x11) ? 0 : 4;
        ui_text_draw_wrapped(0xE6, 0xE6, 0xE6, msg_buf, 0xC9, 0xAA - off, 400, 0xE3, 1);
        ui_text_set_shadow(0.0f, 0.0f);
    }

    if (*(s16 *)(base + 0xC4) != 0) {
        ui_text_select_font(0);
        ui_text_set_shadow(2.0f, 1.0f);
        ui_text_draw_wrapped(0xE0, 0xE0, 10, ui_string_get(0x963), 0xA6, 0x11C, 0x15A, 0x184, 1);
        ui_text_set_shadow(0.0f, 0.0f);
        *(s16 *)(base + 0xC4) -= 1;
        if (D_0022B1CD >= 0 && (D_0022B1D9 == 2 || D_0022B1D9 == -5 || D_0022B1DB == -5)) {
            prog = D_0022B1CD;
            if (prog > *(s32 *)(base + 0xCC)) {
                prog = *(s32 *)(base + 0xCC);
            }
            ui_draw_rect(5, 5, 5, 0xBF, 0x109, 0x148, 0x114, -0xD8);
            ui_draw_rect(0x7B, 0x7B, 0xEB, 0xBE, 0x109, 0x146 - (s32)(((f32)prog / (f32)*(s32 *)(base + 0xCC)) * 136.0f), 0x112, 0);
            ui_draw_box_outline(0xF0, 0xF0, 0xF0, 0xBE, 0x109, 0x146, 0x112, 1, 0);
        }
    }

    ui_pad_poll();
    for (i = 0; i < (s32)D_0022871A; i++) {
        if (can_act) {
            if (D_0022871E != 0 && D_00228720 == 0 && D_0022B1CC != -1 && D_0022B1D9 != 3 && D_0022B1D9 != 4) {
                if ((*(u32 *)(base + i * 4 + 0xE4) & 0x10) != 0) {
                    *(u32 *)(base + i * 4 + 0xE4) ^= 0x10;
                }
            }
        } else if (D_0022B1CC != -1) {
            *(u32 *)(base + i * 4 + 0xE4) = 0;
            *(u32 *)(base + i * 4 + 0xEC) = GP32(0xBC8);
            base[i + 0xF4] = 1;
        }
    }

    *(u16 *)(base + 0x968) = 0;
    if (D_0022B1CC == -1) {
        st = ui_dialog_prompt(0, 0x96, ui_string_get(0x960), &D_0022AC7D, pad_id);
        if (st != -1) {
            if (st == 0) {
                D_0022B1CC = 0;
            } else {
                D_0022B1CC = ((u8)memcard_format(D_0022AC80, 0) == 0) ? -2 : 0;
            }
        }
        *(u16 *)(base + 0x968) = 1;
    } else {
        if (D_0022B1CC == 1) {
            if (st != 2) {
                memcard_ui_update_dialogs(1);
            }
            if (D_0022B1D9 != 0) {
                goto end_menu;
            }
        } else {
            *(u8 *)(GP32(0x120C) + 0xD3) = 0;
            if (D_0022B1C4 != 2 && D_0022AC7E == 0) {
                base[0x978] = 0;
            }
            ui_menu_navigate(base + 0xF80, 3);
        }
        if (base[8] != base[9] && base[8] < (u32)min_idx) {
            base[8] = base[9];
        }
    }

end_menu:
    ui_pad_update_repeat();
    if (base[7] != 0) {
        base[0x978] = 0;
        D_00228720 = 0;
        if (D_0022871E != 0) {
            *(s16 *)(base + 4) = D_0022871E;
            D_0022871E = 0;
        }
    }
}
