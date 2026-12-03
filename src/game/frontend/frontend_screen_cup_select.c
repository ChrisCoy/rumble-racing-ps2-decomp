/* @orig func_00190D00 0x00190D00 */
#include "ps2types.h"

extern void ui_select_bimg(s32);
extern void ui_load_gimg_to_slot(s32, s32, s32, s32, s32, s32);
extern void strcpy(char *, char *);
extern void ui_highlight_pulse(s32 *, s32 *, s32 *, s32);
extern void ui_draw_wave_background(s32);
extern void ui_draw_help_banner(s32 arg0, const char *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);  /* original also sets $t2 (0/2); callee ignores it */
extern void ui_draw_line(s32 r, s32 g, s32 b, s32 x0, s32 y0, s32 x1, s32 y1, s32 thickness, s32 alpha_mode);
extern void ui_draw_rect(s32, s32, s32, s32, s32, s32, s32, s32);
extern void ui_draw_frame_border(s32 unused0, s32 unused1, s32 unused2, s32 maxY, s32 maxX, s32 minY, s32 minX, s32 mode);
extern void ui_draw_box_outline(s32 a0, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern void ui_draw_sprite_quad(f32 f12, f32 f13, f32 f14, f32 f15, f32 f16, s32 s0);
extern void ui_text_select_font(s32);
extern char *ui_string_get(s32);
extern s32 ui_text_draw_wrapped(s32 r, s32 g, s32 b, u32 tag, s32 offsetX, s32 offsetY, s32 width, s32 height, s32 alignment);
extern u32 strlen(char *);
extern void ui_text_draw(s32, s32, s32, char *, s32, s32, s32);
extern void ui_set_global_alpha(f32);
extern void ui_pad_poll(void);
extern s32 ui_pad_button_hit(s32, s32, s32);
extern void ui_grid_navigate(s32, s32);
extern void audio_play_ui_sfx(s32, s32);
extern void ui_pad_update_repeat(void);
extern void frontend_build_race_roster(s32 param_1);

extern u8 D_0022871A;
extern u8 D_00228640[];
extern char D_001E8C38[];

void frontend_screen_cup_select(void) {
    u8 *base;
    u8 p_id;
    s32 c0, c1, c2;
    s32 y_base, max_prog, bg_idx, bg_p, i, x_ch, y_end2;
    u32 ch_idx, len;
    f32 ratio;
    char ch_buf[2];
    s16 y0, y1, w, kx0, kx1, ky0, ky1;

    base = (u8 *)GP32(0x120C);
    if (base[6] != 0) {
        ui_select_bimg(2);
        ui_load_gimg_to_slot(0, 0, 0xC0, 0x80, 0xBE, 0x73);
        ui_load_gimg_to_slot(1, 1, 0xA0, 0x30, 0x97, 0x2F);
        ui_load_gimg_to_slot(2, 2, 0xA0, 0x30, 0x97, 0x2F);
        *(u16 *)(base + 0xC4) = 0;
        *(u16 *)(base + 0x968) = 0;
        *(u16 *)(base + 0x96A) = 0;
        *(u16 *)(base + 0x96C) = 0;
        *(u16 *)(base + 0x934) = 6;
        *(u16 *)(base + 0x932) = 6;
        *(u16 *)(base + 0x938) = 4;
        *(u16 *)(base + 0x936) = 4;
        if (*(s16 *)(base + 2) != 0x76C) {
            base[0x918] = D_0022871A;
            base[0x91B] = 0;
            base[0x91C] = 1;
        }
        p_id = base[0x91B];
        if (D_00228640[p_id * 11 + 0xCD] == 0) {
            strcpy((char *)(base + p_id * 10 + 0x91D), D_001E8C38);
        } else {
            strcpy((char *)(base + p_id * 10 + 0x91D), (char *)(D_00228640 + p_id * 11 + 0xC4));
        }
        p_id = base[0x91C];
        if (D_00228640[p_id * 11 + 0xCD] == 0) {
            strcpy((char *)(base + p_id * 10 + 0x91D), D_001E8C38);
        } else {
            strcpy((char *)(base + p_id * 10 + 0x91D), (char *)(D_00228640 + p_id * 11 + 0xC4));
        }
    }

    ui_highlight_pulse(&c0, &c1, &c2, 1);
    y_base = (base[0x918] == 1) ? 0 : -10;
    ch_buf[1] = 0;
    max_prog = (u32)base[0x918] * 0xCC + 4 + ((base[0x918] == 2) ? 2 : -7);
    ratio = (f32)*(s16 *)(base + 0x968) / (f32)max_prog;

    ui_draw_wave_background(0x800);
    bg_idx = (*(s16 *)(base + 2) == 0x514 || *(s16 *)(base + 2) == 400) ? 4 : 0x10;
    if (base[0x918] == 1) {
        ui_draw_help_banner(0, (const char *)((u32 *)&GP8(0x13B0))[bg_idx], 0x21, y_base + 400, 0x24, 0x1DA);
    } else {
        bg_p = (*(s16 *)(base + 0x932) == 0xFF) ? 0xD : bg_idx;
        ui_draw_help_banner(base[0x91B], (const char *)((u32 *)&GP8(0x13B0))[bg_p], 0x2C, y_base + 0xCB, 0x24, 0x1C3);
        bg_p = (*(s16 *)(base + 0x934) == 0xFF) ? 0xD : bg_idx;
        ui_draw_help_banner(base[0x91C], (const char *)((u32 *)&GP8(0x13B0))[bg_p], 0x2C, y_base + 0x19A, 0x24, 0x1D7);
        ui_draw_line(0x102, 0x102, 0x118, 0x29, 0xE3, 0x1AB, 0xE3, 2, 0);
    }

    for (i = 0; i < (s32)base[0x918]; i++) {
        p_id = base[i + 0x91B];
        y0 = (s16)y_base + 0x42;
        y1 = (s16)(s32)((f32)y0 + ratio * (f32)((s16)(y_base + 0xB4) - y0));
        ui_draw_rect(0x32, 0x32, 0x32, 0x107, y0, 0x1A7, y1, -0xA1);
        ui_draw_frame_border(0, 0, 0, 0x107, y0, 0x1A6, y1 - 1, 2);
        ui_draw_box_outline(0x80, 0x80, 0x50, 0x107, y0, 0x1A6, y1 - 1, 1, -0x100);

        y0 = (s16)y_base + 0x46;
        y_end2 = (s16)(s32)((f32)y0 + ratio * (f32)((s16)(y_base + 0x75) - y0));
        ui_draw_sprite_quad(267.0f, (f32)y0, 418.0f, (f32)y_end2, 0.0f, p_id + 1);
        ui_text_select_font(0);
        ui_text_draw_wrapped(0xE0, 0xE0, 10, (u32)ui_string_get((s8)base[p_id + 0x919] + 2000), 0x10A, y0 + 0x48, 0x19E, y_end2 + 0x55, 1);

        if (*(s16 *)(base + 0x968) == max_prog) {
            if (*(s16 *)(base + i * 2 + 0x932) == 0xFF) {
                if (*(s16 *)(base + i * 2 + 0x96A) > 0) {
                    *(s16 *)(base + i * 2 + 0x96A) -= (s16)(s32)((f32)(s32)GP32(0xBC4) * 0.25f);
                    if (*(s16 *)(base + i * 2 + 0x96A) < 0) {
                        *(s16 *)(base + i * 2 + 0x96A) = 0;
                    }
                }
            } else if (*(s16 *)(base + i * 2 + 0x96A) < 100) {
                *(s16 *)(base + i * 2 + 0x96A) += (s16)(s32)((f32)(s32)GP32(0xBC4) * 0.2f);
                if (*(s16 *)(base + i * 2 + 0x96A) > 100) {
                    *(s16 *)(base + i * 2 + 0x96A) = 100;
                }
            }

            ui_text_select_font(1);
            x_ch = 0x115;
            for (ch_idx = 0; ch_idx < strlen((char *)(base + p_id * 10 + 0x91D)); ch_idx++) {
                ch_buf[0] = (char)base[p_id * 10 + ch_idx + 0x91D];
                ui_text_draw(5, 5, 5, ch_buf, x_ch, y_base + 0x5D, 1);
                x_ch += 0x12;
            }
            if (*(s16 *)(base + i * 2 + 0x932) != 0xFF && (s32)ch_idx < 8) {
                ui_draw_rect(c2 * 2 + 0x14, c2 * 2 + 0x14, c2 * 2 + 0x6E, ch_idx * 0x12 + 0x110, y_base + 0x5E, ch_idx * 0x12 + 0x120, y_base + 0x71, -(c2 * 3 + 0x9B));
            }
            if (*(s16 *)(base + i * 2 + 0x932) != 0xFF || *(s16 *)(base + i * 2 + 0x96A) != 0) {
                ui_set_global_alpha((f32)*(s16 *)(base + i * 2 + 0x96A) * 0.01f);
                ui_draw_sprite_quad(47.0f, (f32)(y_base + 0x41), 237.0f, (f32)(y_base + 0xB5), 0.0f, 0);
                ui_draw_frame_border(0, 0, 0, 0x2F, y_base + 0x41, 0xED, y_base + 0xB6, 1);
                ui_set_global_alpha(1.0f);
                w = (*(s16 *)(base + i * 2 + 0x936) < 4) ? 1 : 3;
                ky0 = (s16)y_base + *(s16 *)(base + i * 2 + 0x936) * 0x17 + 0x41;
                ky1 = (s16)y_base + *(s16 *)(base + i * 2 + 0x936) * 0x17 + 0x59;
                kx0 = *(s16 *)(base + i * 2 + 0x932) * 0x15 + 0x2F;
                kx1 = kx0 + w * 0x15;
                ui_draw_rect(0x80, 0x80, 0x80, kx0, ky0, kx1 - 1, ky1 - 1, (c0 + 1) * -4);
                ui_draw_box_outline(c0 << 3, c1 << 3, c2 << 3, kx0, ky0, kx1, ky1, 2, 0);
            }
        }
        y_base += 0xCC;
    }

    ui_pad_poll();
    for (i = 0; i < (s32)base[0x918]; i++) {
        p_id = base[i + 0x91B];
        if (ui_pad_button_hit(0x40, p_id, 1) == 0) {
            if (ui_pad_button_hit(0x10, p_id, 1) == 0) {
                if (*(s16 *)(base + i * 2 + 0x932) != 0xFF) {
                    ui_grid_navigate(i, p_id);
                }
            } else {
                if (*(s16 *)(base + p_id * 2 + 0x932) == 0xFF) {
                    *(u16 *)(base + p_id * 2 + 0x932) = 6;
                    *(u16 *)(base + p_id * 2 + 0x936) = 4;
                    audio_play_ui_sfx(0x5C, -1);
                } else if (*(s16 *)(base + 2) == 0x514 || *(s16 *)(base + 2) == 400) {
                    *(u16 *)(base + 4) = 0;
                }
            }
        } else if (*(s16 *)(base + i * 2 + 0x936) == 4) {
            w = *(s16 *)(base + i * 2 + 0x932);
            if (w == 0) {
                if (strlen((char *)(base + p_id * 10 + 0x91D)) < 8) {
                    len = strlen((char *)(base + p_id * 10 + 0x91D));
                    base[p_id * 10 + len + 0x91E] = 0;
                    len = strlen((char *)(base + p_id * 10 + 0x91D));
                    base[p_id * 10 + len + 0x91D] = 0x20;
                    audio_play_ui_sfx(0x57, -1);
                } else {
                    audio_play_ui_sfx(0x4C, -1);
                }
            } else if (w == 3) {
                if (strlen((char *)(base + p_id * 10 + 0x91D)) != 0) {
                    len = strlen((char *)(base + p_id * 10 + 0x91D));
                    base[p_id * 10 + len + 0x91C] = 0;
                    audio_play_ui_sfx(0x58, -1);
                }
            } else if (w == 6) {
                if (base[0x918] == 1 ||
                    (*(s16 *)(base + (i == 0) * 2 + 0x932) == 0xFF && *(s16 *)(base + (i == 0) * 2 + 0x936) == 0xFF)) {
                    w = *(s16 *)(base + 2);
                    if (w == 2000 || w == 0x76C) {
                        *(u16 *)(base + 4) = 0x578;
                    } else {
                        if (w == 0x514) {
                            *(u16 *)(base + 0xC4) = 1;
                        }
                        *(u16 *)(base + 4) = 0;
                    }
                } else {
                    audio_play_ui_sfx(0x48, -1);
                }
                *(u16 *)(base + i * 2 + 0x936) = 0xFF;
                *(u16 *)(base + i * 2 + 0x932) = 0xFF;
            }
        } else if (*(s16 *)(base + i * 2 + 0x932) != 0xFF) {
            if (strlen((char *)(base + p_id * 10 + 0x91D)) < 8) {
                len = strlen((char *)(base + p_id * 10 + 0x91D));
                base[p_id * 10 + len + 0x91E] = 0;
                u8 ch = (&GP8(-0x4D40))[*(s16 *)(base + i * 2 + 0x932) + *(s16 *)(base + i * 2 + 0x936) * 9];
                len = strlen((char *)(base + p_id * 10 + 0x91D));
                base[p_id * 10 + len + 0x91D] = ch;
                len = strlen((char *)(base + p_id * 10 + 0x91D));
                if (((s8)base[p_id * 10 + len + 0x91C] < '0' || (len = strlen((char *)(base + p_id * 10 + 0x91D)), '9' < (s8)base[p_id * 10 + len + 0x91C])) &&
                    (strlen((char *)(base + p_id * 10 + 0x91D)) == 1 || (len = strlen((char *)(base + p_id * 10 + 0x91D)), base[p_id * 10 + len + 0x91B] == ' '))) {
                    len = strlen((char *)(base + p_id * 10 + 0x91D));
                    base[p_id * 10 + len + 0x91C] -= 0x20;
                }
                audio_play_ui_sfx(0x56, -1);
            } else {
                audio_play_ui_sfx(0x4C, -1);
            }
        }
    }

    ui_pad_update_repeat();
    if (*(s16 *)(base + 0x968) < max_prog) {
        *(s16 *)(base + 0x968) += (s16)(s32)((f32)(s32)GP32(0xBC4) * 0.8f);
        if (*(s16 *)(base + 0x968) > max_prog) {
            *(s16 *)(base + 0x968) = (s16)max_prog;
        }
    }

    if (base[7] != 0) {
        for (i = 0; i < (s32)base[0x918]; i++) {
            p_id = base[i + 0x91B];
            if (*(s16 *)(base + i * 2 + 0x932) == 0xFF) {
                if (strlen((char *)(base + p_id * 10 + 0x91D)) == 0) {
                    D_00228640[p_id * 11 + 0xCD] = 0;
                } else {
                    strcpy((char *)(D_00228640 + p_id * 11 + 0xC4), (char *)(base + p_id * 10 + 0x91D));
                    D_00228640[p_id * 11 + 0xCD] = 1;
                }
            }
        }
        if (*(s16 *)(base + 0xC4) != 0) {
            frontend_build_race_roster(0);
            *(u16 *)(GP32(0x120C) + 4) = 0x7B6;
        }
    }
}
