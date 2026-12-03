/* @orig func_001901C0 0x001901C0 */
#include "ps2types.h"

extern void ui_select_bimg(s32); /* func_001A0090 */
extern s32 ui_sprite_slot_bind_tex(s32, s32, s32, s32, s32, s32, s32, s32); /* func_001A5C30 */
extern void frontend_sync_pad_config(s32 param_1, s32 param_2, s32 param_3); /* func_001A5340 */
extern void ui_draw_wave_background(s32); /* func_001A0180 */
extern void strcpy(char *, char *); /* func_0011AF44 */
extern void ui_highlight_pulse(s32 *, s32 *, s32 *, s32); /* func_001A4800 */
extern s8 pad_get_type(s32); /* func_00123160 */
extern void ui_draw_rect(s32, s32, s32, s32, s32, s32, s32, s32); /* func_001A1CF0 */
extern void ui_draw_line(s32 r, s32 g, s32 b, s32 x0, s32 y0, s32 x1, s32 y1, s32 thickness, s32 alpha_mode); /* func_001A1780 */
extern void ui_draw_frame_border(s32 unused0, s32 unused1, s32 unused2, s32 maxY, s32 maxX, s32 minY, s32 minX, s32 mode); /* func_001A2C50 */
extern void ui_text_select_font(s32); /* func_001A4C50 */
extern char *ui_string_get(s32); /* func_001A75A0 */
extern void ui_text_draw(s32, s32, s32, char *, s32, s32, s32); /* func_001A32F0 */
extern void sprintf(char *, const char *, char *, s32); /* func_0011AA40 */
extern void ui_text_set_shadow(f32, f32); /* func_001A4D30 */
extern void ui_draw_sprite_quad(f32 f12, f32 f13, f32 f14, f32 f15, f32 f16, s32 s0); /* func_001A0F20 */
extern void text_set_advance_scale(f32); /* func_0012B870 */
extern void ui_draw_help_banner(s32 arg0, const char *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5); /* original also sets $t2=2, unused */
extern void ui_pad_poll(void); /* func_00188ED0 */
extern s8 ui_pad_button_hit(s32, s32, s32); /* func_00189090 */
extern void audio_play_ui_sfx(s32, s32); /* func_001AB7D0 */
extern s32 ui_dialog_prompt(s32, s32, char *, void *, s32); /* func_001A2240 */
extern void pad_set_vibration_enabled(s32, s32); /* func_00123430 */
extern void pad_set_small_motor(s32, s32); /* func_00123200 */
extern s32 pad_has_vibration(s32); /* func_00123340 */
extern void ui_pad_update_repeat(void); /* func_00189190 */

extern u8 D_0022871A;
extern u8 D_0022A044;
extern u8 D_0022871D;
extern u8 D_00228640[];
extern char *D_001EB870[];
extern const char D_001E8C30[];
extern const char D_001E8C28[];

void frontend_screen_controller(void) {
    u8 *base;
    s32 first_draw, init_p2, i, j, y_off, h_bar, y_top, dir, res;
    char buf0[128];
    char buf1[128];
    char tmp_str[36];
    char *cur_buf;
    s32 c0, c1, c2;
    u8 *p_cfg, *tbl_ptr;
    s8 pad_t, p2_btn;

    base = (u8 *)GP32(0x120C);
    first_draw = 1;
    init_p2 = 0;

    if (base[6] != 0) {
        ui_select_bimg(4);
        ui_sprite_slot_bind_tex(0x100, 0x100, 2, 0, 0x100, 0x100, 0x100, 0x100);
        frontend_sync_pad_config(-1, 0, 0);
        base[0x461] = D_0022871A;
        for (i = 0; i < 2; i++) {
            base[i + 0xA08] = 0xFF;
            D_00228640[i + 0x1A02] = 0xFF;
            *(u32 *)(base + i * 4 + 0x794) = 0;
            base[i + 0x91B] = 0;
        }
        base[0x790] = 0xFF;
        base[0x791] = 0xFF;
        *(u32 *)(base + 0xC8) = D_0022A044;
        *(u16 *)(base + 0xC4) = 0;
        D_0022871A = 1;
        init_p2 = ((s8)base[0xF8] == 1);
        *(char ***)&GP32(-0x5E24) = D_001EB870;
    }

    ui_draw_wave_background(0x800);
    base[0xD3] = 0;
    strcpy(buf0, (char *)GP32(0x13E0));
    strcpy(buf1, (char *)GP32(0x13E0));
    ui_highlight_pulse(&c0, &c1, &c2, 1);

    cur_buf = buf0;
    y_off = 0;
    for (i = 0; i < 2; i++) {
        p_cfg = D_00228640 + i;
        pad_t = pad_get_type(i);
        base[i + 0xA0A] = (pad_t < 2) ? 0 : 4;
        if (base[i + 0xA0A] != base[i + 0xA08]) {
            if (i == 1 && D_0022871A == 1 && base[0xA09] == 0) {
                D_0022871A = 2;
            }
            base[i + 0xA08] = base[i + 0xA0A];
            pad_t = (s8)base[i + 0xA0A];
            if (pad_t == 4) {
                p_cfg[0x1A02] = 0;
            } else if (pad_t == 3) {
                p_cfg[0x1A02] = 1;
            } else if (pad_t == 2) {
                p_cfg[0x1A02] = 2;
            } else {
                p_cfg[0x1A02] = 0xFF;
                base[i + 0x91B] = 0;
            }
            if ((s8)p_cfg[0x1A02] == -1 && i == 1) {
                D_0022871A = 1;
            }
        }

        ui_draw_rect(0x3B, 0x3D, 0x32, 0x21, y_off + 0x34, 0x1BA, y_off + 0xC9, -0xBF);
        h_bar = *(s32 *)(base + i * 4 + 0x794) / 1000;
        y_top = (y_off + 0x32) - h_bar;
        ui_draw_rect(0x3B, 0x3D, 0x32, 0x21, y_top, 0xAF, y_off + 0x30, -0xC9);
        ui_draw_line(0xAB, 0x9D, 0x87, 0x22, y_off + 0x31, 0xAE, y_off + 0x31, 1, -0x81);
        ui_draw_line(0xF0, 0xDC, 0xBE, 0x22, (y_off + 0x31) - h_bar, 0xAE, (y_off + 0x31) - h_bar, 1, 0);
        ui_draw_line(0xF0, 0xDC, 0xBE, 0x22, y_top, 0x23, y_top, 1, 0);
        ui_draw_line(0xF0, 0xDC, 0xBE, 0xAD, y_top, 0xAE, y_top, 1, 0);
        ui_draw_line(0xF0, 0xDC, 0xBE, 0x21, y_top, 0x21, y_off + 0x35, 1, 0);
        ui_draw_line(0xF0, 0xDC, 0xBE, 0xAE, y_top, 0xAE, y_off + 0x33, 1, 0);
        ui_draw_frame_border(0xF0, 0xDC, 0xBE, 0x21, y_off + 0x34, 0x1B9, y_off + 0xC9, 0);

        if ((s8)p_cfg[0x1A02] == -1 || i >= (s32)D_0022871A) {
            ui_text_select_font(0);
            ui_text_draw(0xE0, 0xE0, 10, ui_string_get(0x9CA), 0x2A, y_off + 0x20, 0);
            if ((s8)p_cfg[0x1A02] == -1) {
                sprintf((char *)(base + 0x23), D_001E8C30, ui_string_get((pad_get_type(i) == 1) + 0xFA2), i + 1);
                ui_text_select_font(1);
                ui_text_draw(c0 + 0x9B, c1 + 0x9B, c2 + 0x9B, (char *)(base + 0x23), 0xED, y_off + 0x4D, 1);
            } else {
                ui_text_select_font(1);
                ui_text_draw(0xE0, 0xE0, 10, ui_string_get(0xFA1), 0xED, y_off + 0x48, 1);
                ui_text_select_font(0);
                ui_text_set_shadow(1.0f, 0.95f);
                ui_text_draw(c0 + 0x9B, c1 + 0x9B, c2 + 0x9B, ui_string_get(0x9C4), 0xED, y_off + 0x61, 1);
                ui_text_draw(c0 + 0x9B, c1 + 0x9B, c2 + 0x9B, ui_string_get(0x9C5), 0xED, y_off + 0x71, 1);
                ui_text_set_shadow(0.0f, 0.0f);
            }
        } else {
            tbl_ptr = &GP8(-0x5E20) + (u32)p_cfg[0x1A04] * 19;
            ui_text_select_font(0);
            sprintf(tmp_str, D_001E8C28, ui_string_get(0x9CB), p_cfg[0x1A04] + 1);
            ui_text_draw(0xE0, 0xE0, 10, tmp_str, 0x2F, y_off + 0x20, 0);
            ui_draw_sprite_quad(105.0f, (f32)(y_off - 2), 361.0f, (f32)(y_off + 0xFE), 0.0f, (s8)p_cfg[0x1A02]);
            text_set_advance_scale(1.05f);
            ui_text_set_shadow(1.0f, 0.95f);
            for (j = 0; j < 9; j++) {
                char **str_arr = *(char ***)&GP32(-0x5E24);
                ui_text_draw(0x9B, 0x9B, 0x9B, str_arr[tbl_ptr[j + 1]], 0x86, y_off + 0x37 + j * 0x10, 2);
                ui_text_draw(0x9B, 0x9B, 0x9B, str_arr[tbl_ptr[j + 10]], 0x14A, y_off + 0x37 + j * 0x10, 0);
            }
            ui_text_draw(0x9B, 0x9B, 0x9B, (*(char ***)&GP32(-0x5E24))[tbl_ptr[0]], 0xF2, y_off + 0x3E, 1);
            ui_text_set_shadow(0.0f, 0.0f);
            if (first_draw) {
                text_set_advance_scale(1.0f);
                ui_text_draw(0xE0, 0xE0, 10, (*(char ***)&GP32(-0x5E24))[20], 0xED, 400, 1);
                first_draw = 0;
            }
            text_set_advance_scale(1.1f);
            if (base[i + 0x91B] == 0 && pad_get_type(i) > 1) {
                ui_draw_help_banner(i, cur_buf, 0xB2, y_off + 0x1F, 0xB2, 0x1B9);
            }
        }
        y_off += 0xB9;
        cur_buf += 0x80;
    }

    ui_pad_poll();
    p2_btn = 0;
    if (D_0022871A == 1) {
        p2_btn = ui_pad_button_hit(0x40, 1, 1);
    }
    if (base[0x91C] == 0 && (p2_btn != 0 || init_p2) && D_0022871A == 1) {
        D_0022871A = 2;
        if (p2_btn != 0) {
            audio_play_ui_sfx(0x48, -1);
        }
    }

    y_off = 0;
    for (i = 0; i < (s32)D_0022871A; i++) {
        p_cfg = D_00228640 + i;
        if (base[i + 0x91B] == 1) {
            base[0xF8] = 0xFF;
            res = ui_dialog_prompt(0, y_off + 0x37, ui_string_get(0x9C6), base + i + 0x919, i);
            if (res != -1) {
                if ((s8)base[0xF8] >= 0) {
                    if (res == 0) {
                        pad_set_vibration_enabled(i, 0);
                    } else {
                        pad_set_vibration_enabled(i, 1);
                        pad_set_small_motor(i, 1);
                    }
                    p_cfg[0x1A06] = (res != 0);
                }
                base[i + 0x91B] = 0;
            }
        } else {
            base[i + 0x91B] = 0;
            dir = 0;
            if (ui_pad_button_hit(0x8000, i, 1) != 0) {
                dir = -1;
            } else if (ui_pad_button_hit(0x2000, i, 1) != 0) {
                dir = 1;
            }
            if (dir == 0) {
                if (ui_pad_button_hit(0x10, i, 1) != 0) {
                    *(u16 *)(base + 4) = 400;
                } else if (ui_pad_button_hit(4, i, 1) != 0 && pad_has_vibration(i) != 0) {
                    base[i + 0x919] = p_cfg[0x1A06];
                    base[i + 0x91B] = 1;
                    audio_play_ui_sfx(0x48, -1);
                }
            } else {
                dir += p_cfg[0x1A04];
                if (dir < 0) {
                    dir += 3;
                } else if (dir > 2) {
                    dir -= 3;
                }
                p_cfg[0x1A04] = (u8)dir;
                base[0xC] = 1;
            }
        }
        y_off += 0xB9;
    }

    ui_pad_update_repeat();
    for (i = 0; i < 2; i++) {
        if (GP16(0x1304) == 0) {
            *(s32 *)(base + i * 4 + 0x794) -= (s32)(s8)base[i + 0x790] * (s32)GP32(0xBC4) * 50;
            if (*(s32 *)(base + i * 4 + 0x794) < 0) {
                *(s32 *)(base + i * 4 + 0x794) = 0;
                base[i + 0x790] = 0;
            } else if (*(s32 *)(base + i * 4 + 0x794) > 20000) {
                *(s32 *)(base + i * 4 + 0x794) = 20000;
                base[i + 0x790] = 0;
            }
        }
    }

    if (base[7] != 0) {
        D_0022871A = base[0x461];
        if (*(u32 *)(base + 0xC8) != D_0022A044) {
            D_0022871D = 1;
        }
    }
}
