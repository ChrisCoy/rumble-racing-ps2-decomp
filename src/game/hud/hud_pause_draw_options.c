/* @orig func_001B3210 0x001B3210 */
#include "ps2types.h"

extern s32 text_get_immediate_mode(void); /* func_0012B390 */
extern void text_set_immediate_mode(s32); /* func_0012B380 */
extern void text_set_font(u32); /* func_0012B370 */
extern void text_set_advance_scale(f32); /* func_0012B870 */
extern void hud_draw_button_prompts(f32, s32); /* func_001AF580 */
extern void gfx_draw_quad_solid(f32, f32, f32, f32, void *); /* func_001AEC40 */
extern void hud_draw_dialog_frame(f32, f32, f32, f32); /* func_001AF2D0 */
extern void text_set_flags(s32); /* func_0012B8F0 */
extern u8 fptoui(f32); /* func_001200A8 */
extern void text_set_scale_xy(f32, f32); /* func_0012B880 */
extern void text_draw(f32, f32, char *); /* func_0012B3A0 */
extern void sprintf(char *, char *); /* func_0011AA40 */
extern void strcpy(char *, char *); /* func_0011AF44 */
extern void strcat(char *, char *); /* func_0011ACD4 */
extern s32 audio_get_ch1_volume(void); /* func_001AC500 */
extern s32 audio_get_ch5_volume(void); /* func_001AC660 */
extern s32 audio_get_ch2_volume(void); /* func_001AC550 */
extern s32 audio_get_ch4_volume(void); /* func_001AC600 */
extern s32 audio_get_output_mode(void); /* func_001AC3E0 */
extern void hud_draw_slider_bar(s32, s32, s32, s32); /* func_001B15A0 */
extern void hud_pause_get_menu_layout(s32, char *, s32 *, s32 *); /* func_001B1720 */
extern s32 strlen(char *); /* func_0011B058 */

extern s8 D_00228887;

static inline f32 u2f(u32 u) {
    union { u32 i; f32 f; } v = { u };
    return v.f;
}

void hud_pause_draw_options(u8 *arg0, s32 arg1) {
    s32 saved_state;
    s32 h_inner, h_box, h_total;
    f32 h_norm;
    char *title;
    u8 *font_ctx;
    s32 y_pos, row, item_idx;
    s32 is_sel, val, bar_val;
    char line_buf[48];
    char sub_buf[40];
    s32 sub_off1, sub_off2;
    u8 ch;
    s32 len;

    h_inner = arg1 * 0x12 + 8;
    is_sel = 0;
    saved_state = text_get_immediate_mode();
    text_set_immediate_mode(1);
    text_set_font(3);
    text_set_advance_scale(1.0f);

    if (GP8(0xAC2) == 0) {
        hud_draw_button_prompts((f32)(h_inner + 0x96) + 56.0f, 1);
    }

    gfx_draw_quad_solid(u2f(0x3e994ca6), u2f(0x3eabcfe5), u2f(0x3ece6734), u2f(0x3d80494e), &GP8(-0x46A0));
    h_box = (arg1 + 2) * 0x12;
    h_total = h_box + 3;
    h_norm = (f32)h_total * u2f(0x3b129cec);
    gfx_draw_quad_solid(u2f(0x3e964b26), u2f(0x3eabcfe5), u2f(0x3bc06030), h_norm, &GP8(-0x46A0));
    gfx_draw_quad_solid(u2f(0x3f33d9ed), u2f(0x3eabcfe5), u2f(0x3bc06030), h_norm, &GP8(-0x46A0));
    gfx_draw_quad_solid(u2f(0x3e994ca6), (f32)(h_box + 0x96) * u2f(0x3b129cec), u2f(0x3ece6734), u2f(0x3bdbeb62), &GP8(-0x46A0));
    gfx_draw_quad_solid(u2f(0x3e994ca6), u2f(0x3ecbe238), u2f(0x3ece6734), (f32)h_inner * u2f(0x3b129cec), &GP8(-0x4690));
    gfx_draw_quad_solid(u2f(0x3e994ca6), (f32)((s8)GP8(0xA53) * 0x12 + 0xB6) * u2f(0x3b129cec), u2f(0x3ece6734), u2f(0x3d374427), &GP8(-0x46A0));
    hud_draw_dialog_frame(153.0f, 150.0f, 212.0f, (f32)h_total);

    if (*(s32 *)(GP32(0xAD0) + 0x2C) != 0) {
        title = (char *)GP32(-0x4824);
    } else {
        title = (char *)GP32(-0x4828);
    }

    font_ctx = (u8 *)GP32(-0x7C40);
    font_ctx[0xF0] = 0;
    *(u32 *)(font_ctx + 0xF8) = 0x3BC49BA6;
    *(u32 *)(font_ctx + 0xFC) = 0x3BE56042;
    text_set_flags(0x10002);

    font_ctx = (u8 *)GP32(-0x7C40);
    font_ctx[0xDC] = 0x12;
    font_ctx[0x94] = fptoui(GPF32(-0x46D0) * 255.0f);
    font_ctx[0x95] = fptoui(GPF32(-0x46CC) * 255.0f);
    font_ctx[0x96] = fptoui(GPF32(-0x46C8) * 255.0f);
    font_ctx[0x97] = fptoui(GPF32(-0x46C4) * 255.0f);

    text_set_scale_xy(1.2f, 1.2f);
    text_draw(0.5f, 0.34675616f, title);
    text_set_scale_xy(1.0f, 1.0f);

    y_pos = 0xB7;
    text_set_flags(0);
    item_idx = 0;
    row = 0;

    do {
        if (((s8)GP8(0xA54) == 0 && item_idx == 3 && D_00228887 != 0) ||
            ((s8)GP8(0xA54) == 0 && item_idx == 4 && *(s32 *)(GP32(0xAD0) + 0x2C) == 0)) {
            item_idx++;
            continue;
        }

        font_ctx = (u8 *)GP32(-0x7C40);
        font_ctx[0xDC] = 0x12;
        if (row == (s8)GP8(0xA53)) {
            font_ctx[0x94] = fptoui(GPF32(-0x4760) * 255.0f);
            font_ctx[0x95] = fptoui(GPF32(-0x475C) * 255.0f);
            font_ctx[0x96] = fptoui(GPF32(-0x4758) * 255.0f);
            font_ctx[0x97] = fptoui(GPF32(-0x4754) * 255.0f);
            is_sel = 1;
        } else {
            font_ctx[0x94] = fptoui(GPF32(-0x4740) * 255.0f);
            font_ctx[0x95] = fptoui(GPF32(-0x473C) * 255.0f);
            font_ctx[0x96] = fptoui(GPF32(-0x4738) * 255.0f);
            font_ctx[0x97] = fptoui(GPF32(-0x4734) * 255.0f);
        }

        if ((s8)GP8(0xA54) == 0 && item_idx == 0 && GP8(0xAC2) != 0) {
            font_ctx = (u8 *)GP32(-0x7C40);
            font_ctx[0xDC] = 0x12;
            if (row == (s8)GP8(0xA53)) {
                font_ctx[0x94] = fptoui(GPF32(-0x46F0) * 255.0f);
                font_ctx[0x95] = fptoui(GPF32(-0x46EC) * 255.0f);
                font_ctx[0x96] = fptoui(GPF32(-0x46E8) * 255.0f);
                font_ctx[0x97] = fptoui(GPF32(-0x46E4) * 255.0f);
            } else {
                font_ctx[0x94] = fptoui(GPF32(-0x46E0) * 255.0f);
                font_ctx[0x95] = fptoui(GPF32(-0x46DC) * 255.0f);
                font_ctx[0x96] = fptoui(GPF32(-0x46D8) * 255.0f);
                font_ctx[0x97] = fptoui(GPF32(-0x46D4) * 255.0f);
            }
            sprintf(line_buf, (char *)GP32(-0x47EC));
        } else {
            u8 str_idx = (&GP8(-0x4620))[item_idx + (s8)GP8(0xA54) * 7];
            strcpy(line_buf, ((char **)&GP8(-0x48D0))[str_idx]);
        }

        if ((s8)GP8(0xA54) == 0) {
            if (item_idx == 2) {
                if (arg0 != (u8 *)0) {
                    s8 hud_mode = *(s8 *)(*(s32 *)(arg0 + 0x158) + 1);
                    if (hud_mode == 2) {
                        strcat(line_buf, (char *)GP32(-0x47D4));
                    } else if (hud_mode == 1) {
                        strcat(line_buf, (char *)GP32(-0x47D8));
                    } else if (hud_mode == 0) {
                        strcat(line_buf, (char *)GP32(-0x47DC));
                    }
                }
            } else if (item_idx == 5) {
                if (*(s32 *)(GP32(0xAD0) + 0x2C) == 0) {
                    if (D_00228887 == 0) {
                        strcat(line_buf, (char *)GP32(-0x47E0));
                    } else {
                        strcat(line_buf, (char *)GP32(-0x47E4));
                    }
                } else {
                    strcat(line_buf, (char *)GP32(-0x47E8));
                }
            }
        } else {
            switch (item_idx) {
            case 0:
                val = (audio_get_ch1_volume() + 1) * 100;
                bar_val = (val < 0) ? ((val + 0x7F) >> 7) : (val >> 7);
                hud_draw_slider_bar(0x119, y_pos + 2, 0x40, bar_val);
                break;
            case 1:
                val = (audio_get_ch5_volume() + 1) * 100;
                bar_val = (val < 0) ? ((val + 0x7F) >> 7) : (val >> 7);
                hud_draw_slider_bar(0x119, y_pos + 2, 0x40, bar_val);
                break;
            case 2:
                val = (audio_get_ch2_volume() + 1) * 100;
                bar_val = (val < 0) ? ((val + 0x7F) >> 7) : (val >> 7);
                hud_draw_slider_bar(0x119, y_pos + 2, 0x40, bar_val);
                break;
            case 3:
                val = (audio_get_ch4_volume() + 1) * 100;
                bar_val = (val < 0) ? ((val + 0x7F) >> 7) : (val >> 7);
                hud_draw_slider_bar(0x119, y_pos + 2, 0x40, bar_val);
                break;
            case 4:
                val = *(s32 *)(GP32(0xAD0) + 0x34);
                if (val == 2) {
                    strcat(line_buf, (char *)GP32(-0x47C8));
                } else if (val == 1) {
                    strcat(line_buf, (char *)GP32(-0x47CC));
                } else if (val == 0) {
                    strcat(line_buf, (char *)GP32(-0x47D0));
                } else if (val == -1) {
                    strcat(line_buf, (char *)GP32(-0x482C));
                }
                break;
            case 5:
                val = audio_get_output_mode();
                if (val == 2) {
                    strcat(line_buf, (char *)GP32(-0x47BC));
                } else if (val == 1) {
                    strcat(line_buf, (char *)GP32(-0x47C0));
                } else if (val == 0) {
                    strcat(line_buf, (char *)GP32(-0x47C4));
                }
                break;
            }
        }

        if (row == (s8)GP8(0xA53) && (s8)GP8(0xA52) > 0) {
            hud_pause_get_menu_layout((s8)GP8(0xA52) != 1, sub_buf, &sub_off1, &sub_off2);
            strcat(line_buf, sub_buf);
            len = strlen(line_buf);
            line_buf[len - sub_off1] = 1;
            ch = ((GP32(0xBD0) & 0x100) == 0) ? 2 : 0xD;
            len = strlen(line_buf);
            line_buf[(len - sub_off1) + 1] = ch;
            len = strlen(line_buf);
            line_buf[len - sub_off2] = 2;
            if (is_sel) {
                font_ctx = (u8 *)GP32(-0x7C40);
                font_ctx[0xDC] = 0x12;
                font_ctx[0x94] = fptoui(GPF32(-0x4750) * 255.0f);
                font_ctx[0x95] = fptoui(GPF32(-0x474C) * 255.0f);
                font_ctx[0x96] = fptoui(GPF32(-0x4748) * 255.0f);
                font_ctx[0x97] = fptoui(GPF32(-0x4744) * 255.0f);
            }
        }

        text_draw(u2f(0x3ea150a8), (f32)y_pos * u2f(0x3b129cec), line_buf);
        y_pos += 0x12;
        row++;
        item_idx++;
    } while (row < arg1);

    text_set_immediate_mode(saved_state);
}
