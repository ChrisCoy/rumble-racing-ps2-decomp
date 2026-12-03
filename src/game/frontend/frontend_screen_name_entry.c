/* @orig func_0018B3B0 0x0018B3B0 */
#include "ps2types.h"

extern void ui_select_bimg(s32); /* func_001A0090 */
extern void ui_load_gimg_to_slot(s32, s32, s32, s32, s32, s32); /* func_001A5B00 */
extern void ui_name_set_default(s32); /* func_001A4E60 */
extern void ui_highlight_pulse(s32 *, s32 *, s32 *, s32); /* func_001A4800 */
extern void ui_draw_wave_background(s32); /* func_001A0180 */
extern void ui_draw_help_banner(s32, u32, s32, s32, s32, s32); /* func_001A27A0 */
extern s32 strlen(char *); /* func_0011B058 */
extern char *ui_string_get(s32); /* func_001A75A0 */
extern s32 strcmp(char *, char *); /* func_0011AE00 */
extern void strcpy(char *, char *); /* func_0011AF44 */
extern void strcat(char *, char *); /* func_0011ACD4 */
extern void ui_draw_button_box(s32, char *, s32, s32); /* func_001A3C90 */
extern void ui_draw_sprite_quad(f32 f12, f32 f13, f32 f14, f32 f15, f32 f16, s32 s0); /* func_001A0F20 */
extern void ui_draw_frame_border(s32 unused0, s32 unused1, s32 unused2, s32 maxY, s32 maxX, s32 minY, s32 minX, s32 mode); /* func_001A2C50 */
extern void ui_draw_rect(s32, s32, s32, s32, s32, s32, s32, s32); /* func_001A1CF0 */
extern void ui_draw_box_outline(s32 a0, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8); /* func_001A1BE0 */
extern void ui_text_select_font(s32 mode); /* func_001A4C50 */
extern void ui_text_set_shadow(f32, f32); /* func_001A4D30 */
extern void ui_text_set_outline(f32); /* func_001A4DD0 */
extern void text_set_scale_xy(f32, f32); /* func_0012B880 */
extern void ui_text_draw(s32, s32, s32, char *, s32, s32, s32); /* func_001A32F0 */
extern void ui_pad_poll(void); /* func_00188ED0 */
extern s32 ui_dialog_prompt(s32, s32, char *, void *, s32); /* func_001A2240 */
extern void frontend_check_cheat_code(char *); /* func_001A5010 */
extern s32 ui_pad_button_hit(s32, s32, s32); /* func_00189090 */
extern void audio_play_ui_sfx(s32, s32); /* func_001AB7D0 */
extern s32 ui_name_is_reserved(char *); /* func_001A4F50 */
extern void ui_grid_navigate(s32, s32); /* func_001A4A70 */
extern void ui_pad_update_repeat(void); /* func_00189190 */

extern u8 D_0022AC7D;
extern char D_001EC9B0[];

void frontend_screen_name_entry(void) {
    u8 *base;
    s32 len;
    char *str;
    char buf[48];
    char ch_buf[2];
    s32 c0, c1, c2;
    s16 w, y0, y1, x0, x1;
    s32 i, x_box0, x_box1, x_txt;
    s32 res;

    base = (u8 *)GP32(0x120C);
    if (base[6] != 0) {
        ui_select_bimg(0xD);
        ui_load_gimg_to_slot(0, 0, 0xC0, 0x80, 0xBE, 0x73);
        ui_name_set_default(-1);
        *(u32 *)(base + 0x9FC) = 0;
        *(u16 *)(base + 0xC4) = 0;
        base[0x9EE] = 0;
        *(u16 *)(base + 0x932) = 0;
        *(u16 *)(base + 0x936) = 0;
        base[0x91D] = 0;
    }

    ui_highlight_pulse(&c0, &c1, &c2, 1);
    ui_draw_wave_background(0x800);
    ui_draw_help_banner(0, GP32(0x13C0), 0x21, 400, 0x24, 0x1DA);

    len = strlen((char *)(base + 0x91D));
    str = ui_string_get(0x848);
    if (strcmp((char *)(base + 0x9EF), str) != 0) {
        str = ui_string_get(0x837);
        strcpy(buf, str);
        strcat(buf, (char *)(base + 0x9EF));
        ui_draw_button_box(2, buf, 0xFF, 0x14F);
    }

    ui_draw_sprite_quad(161.0f, 110.0f, 351.0f, 225.0f, 0.0f, 0);
    ui_draw_frame_border(0, 0, 0, 0xA1, 0x6E, 0x15F, 0xE2, 1);

    if (*(s32 *)(base + 0x9FC) == 0) {
        w = 3;
        if (*(s16 *)(base + 0x936) < 4) {
            w = 1;
        }
        y0 = *(s16 *)(base + 0x936) * 0x17 + 0x6E;
        y1 = *(s16 *)(base + 0x936) * 0x17 + 0x85;
        x0 = *(s16 *)(base + 0x932) * 0x15 + 0xA1;
        x1 = x0 + w * 0x15;
        ui_draw_rect(0x80, 0x80, 0x80, x0, y0, x1 - 1, y1 - 1, -(c0 * 4 + 1));
        ui_draw_box_outline(c0 * 3, c1 * 3, c2 << 3, x0, y0, x1, y1, 2, 0);
    }

    ui_draw_rect(5, 5, 5, 0xA0, 0x10A, 0x15E, 0x12A, -0xA1);
    ui_draw_frame_border(200, 200, 0x114, 0xA0, 0x109, 0x15E, 0x12A, 0);
    ui_text_select_font(0);
    ui_text_set_shadow(2.0f, 0.8f);
    ui_text_set_outline(0.2f);
    text_set_scale_xy(1.1f, 1.22f);

    x_box1 = 0xB9;
    x_box0 = 0xA6;
    x_txt = 0xAD;
    ch_buf[1] = 0;
    for (i = 0; i < 9; i++) {
        ui_draw_rect(0xC0, 0xE2, 0xC0, x_box0, 0x10E, x_box1, 0x127, 0);
        ui_draw_box_outline(0, 0, 0, x_box0 - 1, 0x10E, x_box1, 0x126, 1, 0);
        if (i < len) {
            ch_buf[0] = (char)base[i + 0x91D];
            ui_text_draw(0xD2, 0xD2, 0xD2, ch_buf, x_txt, 0x111, 1);
        }
        x_box1 += 0x14;
        x_box0 += 0x14;
        x_txt += 0x14;
    }

    ui_text_set_outline(0.0f);
    ui_text_select_font(0);
    ui_text_set_shadow(0.0f, 0.0f);

    if (len < 9 && *(s32 *)(base + 0x9FC) == 0) {
        ui_draw_rect(c0 * 2 + 0x14, c1 * 2 + 0x14, c2 * 2 + 0x78, len * 0x14 + 0xA7, 0x111, len * 0x14 + 0xB8, 0x124, 0);
    }

    ui_pad_poll();

    str = *(char **)(base + 0x9FC);
    if (str == (char *)0) {
        if (ui_pad_button_hit(0x40, -1, 1) == 0) {
            if (ui_pad_button_hit(0x10, -1, 1) == 0) {
                ui_grid_navigate(0, -1);
            } else {
                *(u16 *)(base + 4) = 0;
            }
        } else if (*(s16 *)(base + 0x936) == 4) {
            w = *(s16 *)(base + 0x932);
            if (w == 0) {
                if ((u32)strlen((char *)(base + 0x91D)) < 9) {
                    len = strlen((char *)(base + 0x91D));
                    base[len + 0x91E] = 0;
                    len = strlen((char *)(base + 0x91D));
                    base[len + 0x91D] = 0x20;
                    audio_play_ui_sfx(0x57, -1);
                } else {
                    audio_play_ui_sfx(0x4C, -1);
                }
            } else if (w == 3) {
                if (strlen((char *)(base + 0x91D)) != 0) {
                    len = strlen((char *)(base + 0x91D));
                    base[len + 0x91C] = 0;
                    audio_play_ui_sfx(0x5C, -1);
                }
            } else if (w == 6) {
                if (len < 9) {
                    *(char **)(base + 0x9FC) = ui_string_get(0x836);
                    audio_play_ui_sfx(0x4C, -1);
                } else {
                    if (ui_name_is_reserved((char *)(base + 0x91D)) == 0) {
                        *(char **)(base + 0x9FC) = ui_string_get(0x834);
                        audio_play_ui_sfx(0x4C, -1);
                    } else {
                        D_0022AC7D = 0;
                        *(u16 *)(base + 0xC4) = 1;
                        *(char **)(base + 0x9FC) = ui_string_get(0x835);
                        audio_play_ui_sfx(0x4D, -1);
                    }
                }
            }
        } else if (*(s16 *)(base + 0x932) != 0xFF) {
            if (len < 9) {
                base[len + 0x91E] = 0;
                base[len + 0x91D] = (u8)D_001EC9B0[*(s16 *)(base + 0x932) + *(s16 *)(base + 0x936) * 9];
                len = strlen((char *)(base + 0x91D));
                if ((s8)base[len + 0x91C] < '0' || (len = strlen((char *)(base + 0x91D)), '9' < (s8)base[len + 0x91C])) {
                    len = strlen((char *)(base + 0x91D));
                    base[len + 0x91C] -= 0x20;
                }
                audio_play_ui_sfx(0x48, -1);
            } else {
                audio_play_ui_sfx(0x4C, -1);
            }
        }
    } else if (*(s16 *)(base + 0xC4) == 0) {
        if (ui_dialog_prompt(0x9A, 0xAB, str, (void *)0, -1) != -1) {
            *(u32 *)(base + 0x9FC) = 0;
        }
    } else {
        res = ui_dialog_prompt(0x9A, 0xAB, str, &D_0022AC7D, -1);
        if (res != -1) {
            if (res == 0) {
                *(u16 *)(base + 0xC4) = 0;
            } else {
                frontend_check_cheat_code((char *)(base + 0x91D));
                *(u16 *)(base + 4) = 0;
            }
            *(u32 *)(base + 0x9FC) = 0;
        }
    }

    ui_pad_update_repeat();
}
