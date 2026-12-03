/* @orig func_0018E540 0x0018E540 */
#include "ps2types.h"

extern void ui_select_bimg(s32); /* func_001A0090 */
extern void ui_load_cimg_to_slot(u8, u8); /* func_001A5A10 */
extern void ui_draw_wave_background(s32); /* func_001A0180 */
extern void ui_highlight_pulse(s32 *, s32 *, s32 *, s32); /* func_001A4800 */
extern void ui_pad_poll(void); /* func_00188ED0 */
extern void ui_draw_help_banner(s32, u32, s32, s32, s32, s32); /* func_001A27A0 */
extern s32 ui_pad_button_hit(s32, s32, s32); /* func_00189090 */
extern void ui_draw_sprite_clipped(u8, s32, s32, s32, s32); /* func_001A6120 */
extern void ui_text_select_font(s32); /* func_001A4C50 */
extern void ui_text_set_shadow(f32, f32); /* func_001A4D30 */
extern char *ui_string_get(s32); /* func_001A75A0 */
extern void ui_text_draw(s32, s32, s32, char *, s32, s32, s32); /* func_001A32F0 */
extern void ui_draw_frame_border(s32, s32, s32, s32, s32, s32, s32, s32); /* func_001A2C50 */
extern void ui_draw_focus_particles(f32, f32); /* func_0019D630 */
extern void ui_text_set_outline(f32); /* func_001A4DD0 */
extern void strcpy(char *, char *); /* func_0011AF44 */
extern void sprintf(char *, const char *, s32, char *); /* func_0011AA40 */
extern void strcat(char *, const char *); /* func_0011ACD4 */
extern void ui_text_set_alpha(f32); /* func_001A4CE0 */
extern void ui_set_global_alpha(f32); /* func_001A5860 */
extern void ui_draw_rect(s32, s32, s32, s32, s32, s32, s32, s32); /* func_001A1CF0 */
extern void ui_draw_line(s32 r, s32 g, s32 b, s32 x0, s32 y0, s32 x1, s32 y1, s32 thickness, s32 alpha_mode); /* func_001A1780 */
extern u8 *ui_string_resolve(u8 *); /* func_001A4A30 */
extern void ui_text_draw_time(s32, s32, s32, s32, s32, u32); /* func_001A2130 */
extern void frontend_render_3d_preview(f32, f32, f32, f32, f32, f32, s32, s32); /* func_001C6A90 */
extern void ui_pad_update_repeat(void); /* func_00189190 */

extern u8 D_0022871A;
extern u8 D_0022A048;
extern u8 D_00228887;
extern u8 D_0022A049;
extern u8 D_002288B0;
extern u8 D_00228640[];
extern const char D_001E8C10[];
extern const char D_001E8C18[];

void frontend_screen_track_select(void) {
    u8 *base;
    s32 pad_id, i, cnt, next_t, prev_t, b_col;
    f32 fade;
    u8 cur_track, tmp_u8;
    s8 step;
    s32 c0, c1, c2;
    char str_buf[32];
    char sub_buf[20];
    u8 *rec_ptr;

    base = (u8 *)GP32(0x120C);
    pad_id = (D_0022871A == 2) ? -1 : 0;
    fade = (f32)*(s32 *)(base + 0xC8) / 10000.0f;
    cur_track = D_0022A048;

    if (base[6] != 0) {
        ui_select_bimg(5);
        cur_track = D_0022A048;
        D_00228887 = 1;
        prev_t = (s32)cur_track - 1;
        if (prev_t < 0) prev_t += 13;
        else if (prev_t > 12) prev_t -= 13;
        base[0x8F4] = (u8)prev_t;
        base[0x8F7] = cur_track;
        next_t = (s32)cur_track + 1;
        if (next_t < 0) next_t += 13;
        else if (next_t > 12) next_t -= 13;
        base[0x8FA] = (u8)next_t;
        base[0x8FD] = 0;

        for (i = 0; i < 4; i++) {
            base[i * 3 + 0x8F5] = 0;
            base[i * 3 + 0x8F6] = (u8)i;
            ui_load_cimg_to_slot(base[i * 3 + 0x8F4], base[i * 3 + 0x8F6]);
        }
        *(u32 *)(base + 0x8E8) = 0;
        base[0x90C] = 0;
        *(u16 *)(base + 0x90E) = 0;
        base[0x910] = 0;
        *(s32 *)(base + 0xC8) = -3000;
        *(u16 *)(base + 0xC4) = 0;
        base[0x918] = 0;
        base[8] = D_0022A049;
        base[9] = D_0022A049;
    }

    ui_draw_wave_background(0x800);
    ui_highlight_pulse(&c0, &c1, &c2, 2);
    c0 <<= 3; c1 <<= 3; c2 <<= 3;
    ui_pad_poll();
    ui_draw_help_banner(0, GP32(0x1408), 0x21, 400, 0x24, 0x1DA);

    step = (s8)base[0x90C];
    if (step < 0) {
        if (*(s16 *)(base + 0x90E) > -0x77) {
            *(s16 *)(base + 0x90E) += step;
            if (*(s16 *)(base + 0x90E) < -0x76) {
                if (ui_pad_button_hit(0x2000, 0, 0) != 0) {   /* orig a1 = $zero, not pad_id */
                    base[0x910] = 1;
                    goto shift_left;
                }
                *(s16 *)(base + 0x90E) = -0x77;
            }
            for (i = 0; i < 4; i++) {
                ui_draw_sprite_clipped(base[i * 3 + 0x8F6], *(s16 *)(base + 0x90E) + i * 0x77 + 0x4E, 0x28, 0, 1);
            }
            goto after_scroll;
        }
shift_left:
        tmp_u8 = base[0x8F6];
        for (i = 0; i < 9; i++) {
            base[0x8F4 + i] = base[0x8F7 + i];
        }
        cur_track = base[0x8F7];
        base[0x8FF] = tmp_u8;
        if (base[0x910] == 0) {
            for (i = 0; i < 3; i++) {
                ui_draw_sprite_clipped(base[i * 3 + 0x8F6], i * 0x77 + 0x4E, 0x28, 0, 1);
            }
            base[0x90C] = 0;
        } else {
            next_t = (s32)cur_track + 2;
            *(s16 *)(base + 0x90E) += 0x77;
            base[0x8FE] = 0;
            if (next_t < 0) next_t += 13;
            else if (next_t > 12) next_t -= 13;
            base[0x8FD] = (u8)next_t;
            ui_load_cimg_to_slot(base[0x8FD], base[0x8FF]);
            for (i = 0; i < 4; i++) {
                ui_draw_sprite_clipped(base[i * 3 + 0x8F6], *(s16 *)(base + 0x90E) + i * 0x77 + 0x4E, 0x28, 0, 1);
            }
        }
    } else if (step <= 0) {
        for (i = 0; i < 3; i++) {
            ui_draw_sprite_clipped(base[i * 3 + 0x8F6], i * 0x77 + 0x4E, 0x28, 0, 1);
        }
    } else {
        if (*(s16 *)(base + 0x90E) < 0) {
            *(s16 *)(base + 0x90E) += step;
            if (*(s16 *)(base + 0x90E) >= 0) {
                if (ui_pad_button_hit(0x8000, 0, 0) != 0) {   /* orig a1 = $zero, not pad_id */
                    base[0x910] = 1;
                    goto shift_right;
                }
                *(s16 *)(base + 0x90E) = 0;
            }
            for (i = 0; i < 4; i++) {
                ui_draw_sprite_clipped(base[i * 3 + 0x8F6], *(s16 *)(base + 0x90E) + i * 0x77 + 0x4E, 0x28, 0, 1);
            }
            goto after_scroll;
        }
shift_right:
        cur_track = base[0x8F7];
        if (base[0x910] == 0) {
            for (i = 0; i < 3; i++) {
                ui_draw_sprite_clipped(base[i * 3 + 0x8F6], i * 0x77 + 0x4E, 0x28, 0, 1);
            }
            base[0x90C] = 0;
        } else {
            prev_t = (s32)cur_track - 2;
            *(s16 *)(base + 0x90E) -= 0x77;
            tmp_u8 = base[0x8FF];
            for (i = 8; i >= 0; i--) {
                base[0x8F7 + i] = base[0x8F4 + i];
            }
            base[0x8F6] = tmp_u8;
            if (prev_t < 0) prev_t += 13;
            else if (prev_t > 12) prev_t -= 13;
            base[0x8F4] = (u8)prev_t;
            base[0x8F5] = 0;
            ui_load_cimg_to_slot(base[0x8F4], base[0x8F6]);
            for (i = 0; i < 4; i++) {
                ui_draw_sprite_clipped(base[i * 3 + 0x8F6], *(s16 *)(base + 0x90E) + i * 0x77 + 0x4E, 0x28, 0, 1);
            }
        }
    }

after_scroll:
    D_0022A048 = cur_track;
    ui_text_select_font(3);
    ui_text_set_shadow(2.0f, 1.0f);
    ui_text_draw(0xE6, 0xE6, 0xE6, ui_string_get(D_0022A048 + 0x13D8), 0xFE, 0x91, 1);
    ui_draw_frame_border(0, 0, 0, 0xC5, 0x27, 0x138, 0x78, 1);
    ui_draw_focus_particles(58.0f, (f32)(D_0022A049 * 0x1B) + 205.0f);
    ui_text_select_font(1);
    ui_text_set_shadow(2.0f, 1.0f);
    ui_text_set_outline(0.8f);

    strcpy(str_buf, ui_string_get(0xA33));
    rec_ptr = D_00228640 + (u32)D_0022A048 * 100 + 0x1A0C;
    if (*(s32 *)(rec_ptr + 4) == 0) {
        strcpy(sub_buf, ui_string_get(0xA32));
    } else {
        cnt = 0;
        for (i = 0; i < 5; i++) {
            if (*(s32 *)(rec_ptr + i * 0x14 + 4) != 0) cnt++;
        }
        sprintf(sub_buf, D_001E8C10, cnt, ui_string_get((cnt < 2) ? 0xA30 : 0xA31));
    }
    strcat(str_buf, sub_buf);
    strcat(str_buf, D_001E8C18);
    b_col = (D_0022A049 == 0) ? (c2 / 3 + 10) : 200;
    ui_text_draw(200, 0xAF, b_col, str_buf, 0x3F, 0xC4, 0);

    strcpy(str_buf, ui_string_get(0xA34));
    rec_ptr = D_00228640 + (u32)D_0022A048 * 0x8C + 0x1F20;
    if (*(s32 *)(rec_ptr + 4) == 0) {
        strcpy(sub_buf, ui_string_get(0xA32));
    } else {
        cnt = 0;
        for (i = 0; i < 5; i++) {
            if (*(s32 *)(rec_ptr + i * 0x1C + 4) != 0) cnt++;
        }
        sprintf(sub_buf, D_001E8C10, cnt, ui_string_get((cnt < 2) ? 0xA30 : 0xA31));
    }
    strcat(str_buf, sub_buf);
    strcat(str_buf, D_001E8C18);
    b_col = (D_0022A049 == 1) ? (c2 / 3 + 10) : 200;
    ui_text_draw(200, 0xAF, b_col, str_buf, 0x3F, 0xDF, 0);

    ui_text_set_outline(0.0f);
    ui_text_select_font(0);
    ui_text_set_shadow(1.0f, 1.0f);
    ui_text_set_shadow(0.0f, 0.0f);

    if (*(s32 *)(base + 0xC8) > 0 &&
        ((D_0022A049 == 0 && *(s32 *)(D_00228640 + (u32)D_0022A048 * 100 + 0x1A10) != 0) ||
         (D_0022A049 == 1 && *(s32 *)(D_00228640 + (u32)D_0022A048 * 0x8C + 0x1F24) != 0))) {
        ui_text_set_alpha(fade);
        ui_set_global_alpha(fade);
        ui_draw_rect(0x6A, 0x6C, 0xDC, 0x43, 0x110, 0xF1, 0x16A, -((s32)(fade * 150.0f) + 1));
        ui_draw_rect(0x1E, 0x1E, 0x1E, 0x43, 0x110, 0xF1, 0x127, -((s32)(fade * 255.0f) + 1));
        ui_draw_line(0xA0, 0xA0, 0xA0, 0x43, 0x127, 0xF1, 0x127, 1, -((s32)(fade * 255.0f) + 1));
        ui_draw_frame_border((c0 / 2) + 0x52, (c1 / 2) + 0x52, (c2 / 2) + 0x5C, 0x43, 0x110, 0xEF, 0x16A, 2);
        ui_text_set_shadow(1.0f, 1.0f);
        ui_text_select_font(0);
        ui_text_draw(0xE6, 0xE6, 0xE6, ui_string_get((D_0022A049 != 0) ? 0xA3E : 0xA36), 0x99, 0x113, 1);
        ui_text_set_shadow(2.0f, 1.0f);
        if (D_0022A049 == 0) {
            rec_ptr = D_00228640 + (u32)D_0022A048 * 100 + 0x1A0C;
            if (*(s32 *)(rec_ptr + 4) != 0) {
                ui_text_select_font(1);
                ui_text_draw(200, 200, 200, (char *)ui_string_resolve(rec_ptr + 8), 0x99, 0x131, 1);
                ui_text_select_font(0);
                ui_text_draw_time(0xE0, 0xE0, 10, 0x7B, 0x14C, *(u32 *)(rec_ptr + 4));
            }
        } else {
            rec_ptr = D_00228640 + (u32)D_0022A048 * 0x8C + 0x1F20;
            if (*(s32 *)(rec_ptr + 4) != 0) {
                ui_text_select_font(1);
                ui_text_draw(200, 200, 200, (char *)ui_string_resolve(rec_ptr + 8), 0x99, 0x12A, 1);
                ui_text_draw(200, 200, 200, (char *)ui_string_resolve(rec_ptr + 17), 0x99, 0x13D, 1);
                ui_text_select_font(0);
                ui_text_draw_time(0xE0, 0xE0, 10, 0x7B, 0x156, *(u32 *)(rec_ptr + 4));
            }
        }
        ui_text_set_alpha(1.0f);
        ui_text_set_shadow(0.0f, 0.0f);
        ui_set_global_alpha(1.0f);
    }

    ui_text_select_font(1);
    ui_text_set_outline(1.0f);
    if (D_0022A049 == 0) {
        rec_ptr = D_00228640 + (u32)D_0022A048 * 100 + 0x1A0C;
        if (*(s32 *)(rec_ptr + 4) == 0) {
            ui_text_draw(200, 200, 200, ui_string_get(0xA2C), 0x15C, 0x13B, 1);
        } else {
            frontend_render_3d_preview(348.0f, 380.0f, 1.14f, (f32)(u32)(*(s32 *)(base + 0xE0) % 360) * 0.017453292f, 0.0f, 0.0f, 0, 3 - (s8)rec_ptr[0]);
        }
    } else {
        rec_ptr = D_00228640 + (u32)D_0022A048 * 0x8C + 0x1F20;
        if (*(s32 *)(rec_ptr + 4) == 0) {
            ui_text_draw(200, 200, 200, ui_string_get(0xA2C), 0x15C, 0x13B, 1);
        } else {
            frontend_render_3d_preview(348.0f, 380.0f, 1.14f, (f32)(u32)(*(s32 *)(base + 0xE0) % 360) * 0.017453292f, 0.0f, 0.0f, 0, 3 - (s8)rec_ptr[0]);
        }
    }
    ui_text_set_outline(0.0f);

    if (ui_pad_button_hit(0x2000, pad_id, 0) != 0) {
        if ((s8)base[0x90C] == 0) {
            base[0x90C] = 0xFF;
            next_t = (s32)cur_track + 2;
            *(u16 *)(base + 0x90E) = 0;
            if (next_t < 0) next_t += 13;
            else if (next_t > 12) next_t -= 13;
            base[0x8FD] = (u8)next_t;
            base[0x8FE] = 0;
            base[0x8E4] = 0xFF;
            base[0x0C] = 1;
            ui_load_cimg_to_slot(base[0x8FD], base[0x8FF]);
        }
        base[0x910] = 0;
    } else if (ui_pad_button_hit(0x8000, pad_id, 0) != 0) {
        if ((s8)base[0x90C] == 0) {
            base[0x90C] = 1;
            *(s16 *)(base + 0x90E) = -0x77;
            tmp_u8 = base[0x8FF];
            prev_t = (s32)cur_track - 2;
            for (i = 8; i >= 0; i--) {
                base[0x8F7 + i] = base[0x8F4 + i];
            }
            base[0x8F6] = tmp_u8;
            if (prev_t < 0) prev_t += 13;
            else if (prev_t > 12) prev_t -= 13;
            base[0x8F4] = (u8)prev_t;
            base[0x8F5] = 0;
            base[0x8E4] = 0xFF;
            base[0x0C] = 1;
            ui_load_cimg_to_slot(base[0x8F4], base[0x8F6]);
        }
        base[0x910] = 0;
    } else if (ui_pad_button_hit(0x1000, pad_id, 1) != 0) {
        D_0022A049 = (D_0022A049 == 0) ? 1 : 0;
        base[8] = D_0022A049;
    } else if (ui_pad_button_hit(0x4000, pad_id, 1) != 0) {
        D_0022A049 = (D_0022A049 == 0) ? 1 : 0;
        base[8] = D_0022A049;
    } else if (ui_pad_button_hit(0x80, pad_id, 1) != 0) {
        GP16(0x1306) = D_0022A048;
        *(u16 *)(base + 4) = 0x640;
    } else if (ui_pad_button_hit(0x10, pad_id, 1) != 0) {
        GP16(0x1306) = D_002288B0;
        *(u16 *)(base + 4) = 100;
    }

    ui_pad_update_repeat();
    if ((s8)base[0x90C] > 0) {
        *(s32 *)(base + 0xC8) = -3000;
        base[0x90C] = (u8)(s32)((f32)(s32)GP32(0xBC4) * 0.3f);
    } else if ((s8)base[0x90C] < 0) {
        *(s32 *)(base + 0xC8) = -3000;
        base[0x90C] = (u8)(s32)((f32)(s32)GP32(0xBC4) * -0.3f);
    }
    i = *(s32 *)(base + 0xC8) + 0x78;
    if (i < -10000) i = -10000;
    else if (i > 10000) i = 10000;
    *(s32 *)(base + 0xC8) = i;
    *(s32 *)(base + 0xE0) += (s32)((f32)(s32)GP32(0xBC4) * 0.07f);
}
