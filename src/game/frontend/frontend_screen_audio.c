/* @orig func_0018ADD0 0x0018ADD0 */
#include "ps2types.h"

extern void stream_music_start(s32 a0); /* func_001262C0 */
extern u8 stream_music_is_active(void); /* func_00126660 */
extern void ui_pad_poll(void); /* func_00188ED0 */
extern s32 ui_pad_button_hit(s32 a0, s32 a1, s32 a2); /* func_00189090 */
extern void ui_pad_update_repeat(void); /* func_00189190 */
extern void ui_draw_menu_item(s32 sel_x, s32 sel_y, s32 sel_z, void *items, s32 index); /* original also sets $t1=6, unused */
extern void ui_draw_menu_widget(s32 param_1, s32 param_2, s32 param_3, s32 param_4, const char *param_5); /* original also sets $t1=1, unused */
extern void ui_draw_info_box(s32 a0, s32 a1, u32 a2); /* func_0019D4D0 */
extern s32 ui_menu_navigate(u32 a0, s32 a1); /* func_0019F880 */
extern void ui_menu_init_items(u32 a0, s32 a1); /* func_0019FA20 */
extern void ui_select_bimg(s32 a0); /* func_001A0090 */
extern void ui_draw_wave_background(s32 a0); /* func_001A0180 */
extern void ui_draw_sprite_quad(f32 f12, f32 f13, f32 f14, f32 f15, f32 f16, s32 a0); /* func_001A0F20 */
extern void ui_draw_box_outline(s32 a0, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8); /* func_001A1BE0 */
extern void ui_draw_rect(s32 a0, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7); /* func_001A1CF0 */
extern void ui_draw_help_banner(s32 arg0, const char *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5); /* original also sets $t2=0, unused */
extern void ui_highlight_pulse(u32 *a0, u32 *a1, u32 *a2, s32 a3); /* func_001A4800 */
extern s32 ui_sprite_slot_bind_tex(s32 a0, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7); /* func_001A5C30 */
extern void audio_play_ui_sfx(s16 a0, s8 a1); /* func_001AB7D0 */
extern void audio_stop_ui_sfx(void); /* func_001AB820 */
extern void audio_set_output_mode(u8 a0); /* func_001AC3C0 */
extern void audio_set_ch1_volume(u8 a0); /* func_001AC4C0 */
extern void audio_set_ch2_volume(u8 a0); /* func_001AC510 */
extern s32 audio_get_ch2_volume(void); /* func_001AC550 */
extern void audio_set_ch4_volume(u8 a0); /* func_001AC5C0 */
extern void audio_set_ch5_volume(u8 a0); /* func_001AC620 */
extern void audio_stop_music_stream(void); /* func_001AC6B0 */

extern u8 D_00228640[];
extern u8 D_0022A03C[];
extern s8 D_0022A040;
extern u8 D_0022A041;

/* Renders and handles input for the audio/sound options menu screen. */
void frontend_screen_audio(void) {
    u32 sp94, sp98, sp9c;
    u32 s3 = GP32(0x120c);
    s32 s0 = 0;
    s16 d0;
    s32 s4;
    u32 s1;
    u8 *s2;
    s16 s5 = 0;
    s8 s6 = 0;

    if (*(u8 *)(s3 + 6) != 0) {
        ui_select_bimg(0x12);
        ui_menu_init_items(s3 + 0xec0, 6);
        ui_sprite_slot_bind_tex(0x90, 0x10, 1, 0, 0x10, 0x10, 0x10, 0x10);
        if (stream_music_is_active() == 0) {
            stream_music_start(0);
        }
    }

    ui_draw_wave_background(20000);
    d0 = *(s16 *)(s3 + 0xd0);
    if (d0 >= 0x1f) {
        u32 *p = *(u32 **)(s3 + (*(u8 *)(s3 + 8) << 5) + 0xecc);
        if (p != 0) {
            s32 x = (*(s16 *)((u8 *)p + 4) * d0) >> 10;
            s32 y = (*(s16 *)((u8 *)p + 6) * d0) >> 10;
            ui_draw_info_box(x, y, *p);
        }
    }

    ui_draw_help_banner(0, *(const char **)(s3 + (*(u8 *)(s3 + 8) << 5) + 0xec8), 0x21, 400, 0x24, 0x1da);

    s2 = D_00228640;
    s4 = 0;
    s1 = s3;
    do {
        ui_highlight_pulse(&sp94, &sp98, &sp9c, s4 == *(u8 *)(s3 + 8));
        ui_draw_menu_item(sp94, sp98, sp9c, (void *)(s3 + 0xec0), s4);
        if (s4 < 4) {
            s16 y = *(s16 *)(s1 + 0xec6);
            s16 x = *(s16 *)(s1 + 0xec4);
            s32 bar;
            ui_draw_rect(0x32, 0x32, 0x32, x + 0xdc, y + 3, x + 0x131, y + 0x17, -0xd3);
            ui_draw_box_outline(0x96, 0x8c, 0x5a, x + 0xdc, y + 3, x + 0x131, y + 0x17, 1, -0x100);
            bar = ((s32)s2[0x19fc] * 0x41) / 0x7f;
            ui_draw_sprite_quad((f32)(x + 0xde + bar), (f32)(y + 5), (f32)(x + 0xee + bar), (f32)(y + 0x15), 0.0f, 0);
        } else {
            s32 val = 0;
            if (s4 == 5) {
                val = *(s32 *)(ps2_gp + 0x1330 + (D_0022A041 << 2));
            } else if (s4 == 4) {
                val = *(s32 *)(ps2_gp + 0x1340 + (D_0022A040 << 2));
            }
            if (val != 0) {
                ui_draw_menu_widget(sp94, sp98, sp9c, (s32)(s1 + 0xec0), (const char *)val);
            }
        }
        s4++;
        s1 += 0x20;
        s2++;
    } while (s4 < 6);

    ui_pad_poll();
    if (ui_menu_navigate(s3 + 0xec0, 6) == 0) {
        s32 dir = 0;
        u8 mode = *(u8 *)(s3 + 8) >= 4;
        if (ui_pad_button_hit(0x8000, -1, mode) != 0) {
            dir = -1;
        } else if (ui_pad_button_hit(0x2000, -1, mode) != 0) {
            dir = 1;
        }

        if (dir != 0) {
            u8 sel = *(u8 *)(s3 + 8);
            if (sel == 4) {
                s32 v = D_0022A040 + dir;
                if (v < 0) {
                    v += 4;
                } else if (v >= 4) {
                    v -= 4;
                }
                D_0022A040 = (s8)v;
                *(u8 *)(s3 + 0xc) = 1;
            } else if (sel == 5) {
                s32 v = D_0022A041 + dir;
                if (v < 0) {
                    v += 3;
                } else if (v >= 3) {
                    v -= 3;
                }
                D_0022A041 = (u8)v;
                audio_set_output_mode(D_0022A041);
                *(u8 *)(s3 + 0xc) = 1;
            } else {
                s32 v = D_0022A03C[sel] + dir;
                if (v < 0) {
                    v = 0;
                } else if (v >= 0x80) {
                    v = 0x7f;
                }
                D_0022A03C[sel] = (u8)v;
                sel = *(u8 *)(s3 + 8);
                if (sel == 2) {
                    audio_set_ch2_volume(D_0022A03C[sel]);
                } else {
                    if (sel == 0) {
                        audio_set_ch1_volume(D_0022A03C[sel]);
                        s5 = 0x4a;
                        s6 = 1;
                    } else if (sel == 3) {
                        audio_set_ch4_volume(D_0022A03C[sel]);
                        s5 = 0x5b;
                        s6 = 4;
                    } else if (sel == 1) {
                        audio_set_ch5_volume(D_0022A03C[sel]);
                        s5 = 0x5a;
                        s6 = 5;
                    }
                    if (*(s32 *)(s3 + 0x914) == -1) {
                        audio_play_ui_sfx(s5, s6);
                        *(s32 *)(s3 + 0x914) = 1;
                    }
                }
            }
        }
    } else if (*(u8 *)(s3 + 8) != *(u8 *)(s3 + 9)) {
        s0 = 1;
    }

    ui_pad_update_repeat();
    if (*(u8 *)(s3 + 7) != 0) {
        if (audio_get_ch2_volume() != 0) {
            s0 = 1;
        } else {
            if (stream_music_is_active() == 1) {
                audio_stop_music_stream();
            }
            s0 = 1;
        }
    }

    if (s0 != 0 && *(s32 *)(s3 + 0x914) != -1) {
        audio_stop_ui_sfx();
        *(s32 *)(s3 + 0x914) = -1;
    }
}
