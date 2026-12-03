/* @orig func_00183C10 0x00183C10 */
#include "ps2types.h"

extern void ui_clear_state_flag_800(void);
extern void audio_set_ch2_volume(s32);
extern void frontend_screen_debug_menu(void);
extern void frontend_screen_trophy_award(void);
extern void frontend_screen_unlock_reward(void);
extern void frontend_screen_standings(void);
extern void frontend_screen_race_results(void);
extern void frontend_screen_cup_results(void);
extern void frontend_screen_track_preview(void);
extern void frontend_screen_car_select(void);
extern void frontend_screen_cup_select(void);
extern void frontend_screen_controller(void);
extern void frontend_screen_records(void);
extern void frontend_screen_track_select(void);
extern void frontend_screen_memcard(void);
extern void frontend_screen_name_entry(void);
extern void frontend_screen_audio(void);
extern void frontend_screen_settings(void);
extern void frontend_screen_options(void);
extern void frontend_screen_race_mode(void);
extern void frontend_screen_main_menu(void);
extern void ui_sprite_slots_clear(s32 is_extended);
extern void ui_pad_poll(void);
extern char *ui_string_get(s32);
extern s32 ui_dialog_prompt(s32, s32, char *, void *, s32);
extern void ui_pad_update_repeat(void);
extern void audio_play_ui_sfx(s32, s32);
extern void frontend_build_race_roster(s32);
extern s32 pad_get_type(s32);
extern void sprintf(char *, const char *, char *);
extern void ui_draw_button_box(s32, char *, s32, s32);
extern void text_flush_queued(void);
extern s32 stream_music_is_active(void);
extern void audio_stop_music_stream(void);
extern void gs_ot_select_layer(s32);
extern void gs_ot_set_mode(u8, f32);
extern void prim_set_viewport(s32, s32, s32, s32);
extern void render_flush_dirty_state(void);
extern void gs_ot_add_copy(u32, s32);
extern void ui_draw_rect(s32, s32, s32, s32, s32, s32, s32, s32);

extern u32 D_00243840;
extern s16 D_0022871E;
extern s8 D_00228720;
extern u8 D_0022AC7D;
extern u8 D_00228640[];
extern u8 D_0022A03E;
extern u8 D_0022871A;
extern u8 D_00228721;
extern const char D_001E893C[];
extern const char D_001E8940[];

void frontend_dispatch_screen(void) {
    s16 *base;
    s32 is_popup, i, res, pad_id, x_msg, y_msg, alpha;
    s16 state;
    u16 num_p;
    char msg0[128];
    char msg1[128];
    s32 gs_ctx;

    *(u32 *)(GP32(-0x6640) + 0x90) = 0;
    GP32(0x33A0) = 0x241A40;
    D_00243840 = 0;
    base = (s16 *)GP32(0x120C);

    if ((s16)GP16(0x1304) != 0) {
        if ((s32)GP32(0x1300) < 0x100) {
            GP32(0x1300) += (s32)(f32)(s32)GP32(0xBC4);
            if ((s32)GP32(0x1300) > 0xFF) {
                GP32(0x1300) = 0x100;
                if ((s16)GP16(0x1304) == -1) {
                    *((u8 *)base + 7) = 1;
                }
            }
        } else if (base[2] == -1) {
            GP16(0x1304) = 0;
        } else {
            if (base[2] == 0) {
                base[0] = base[1];
                base[1] = -1;
            } else {
                base[1] = base[0];
                base[0] = base[2];
            }
            base[2] = -1;
            *((u8 *)base + 6) = 1;
            *((u8 *)base + 9) = 0;
            *((u8 *)base + 8) = 0;
            GP16(0x1304) = 1;
            GP32(0x1300) = 0;
        }
    }

    is_popup = 0;
    if (D_0022871E != 0) {
        if ((base[0] == 100 && D_00228720 == 0) || base[2] == 100 || base[2] == 600) {
            is_popup = 1;
        }
    }
    if (is_popup) {
        if (D_0022871E == 1) {
            D_0022871E = base[2];
            D_0022AC7D = 0;
        }
        base[2] = -1;
        GP16(0x1304) = 1;
        GP32(0x1300) = 0x100;
    }

    state = base[0];
    if (state == 2000) {
        ui_clear_state_flag_800();
    } else if (state == 0x7B6) {
        for (i = 0; i < 8; i++) {
            D_00228640[i * 0x18 + 4] = 0;
            *(u32 *)(D_00228640 + i * 0x18 + 8) = 0;
            *(u32 *)(D_00228640 + i * 0x18 + 0x0C) = 0;
        }
        GP8(0xAF4) = 0x0B;
        if (*((s8 *)base + 0x22) != 0) {
            audio_set_ch2_volume(D_0022A03E);
            *((u8 *)base + 0x22) = 0;
        }
    } else if (state == 600) {
        frontend_screen_debug_menu();
    } else if (state == 0x708) {
        frontend_screen_trophy_award();
    } else if (state == 0x6A4) {
        frontend_screen_unlock_reward();
    } else if (state == 0x5DC) {
        frontend_screen_standings();
    } else if (state == 0x578) {
        frontend_screen_race_results();
    } else if (state == 0x76C) {
        frontend_screen_cup_results();
    } else if (state == 0x514) {
        frontend_screen_track_preview();
    } else if (state == 0x4B0) {
        frontend_screen_car_select();
    } else if (state == 0x44C) {
        frontend_screen_cup_select();
    } else if (state == 1000) {
        frontend_screen_controller();
    } else if (state == 0x640) {
        frontend_screen_records();
    } else if (state == 900) {
        frontend_screen_track_select();
    } else if (state == 800) {
        frontend_screen_memcard();
    } else if (state == 700) {
        frontend_screen_name_entry();
    } else if (state == 500) {
        frontend_screen_audio();
    } else if (state == 400) {
        frontend_screen_settings();
    } else if (state == 300) {
        frontend_screen_options();
    } else if (state == 200) {
        frontend_screen_race_mode();
    } else if (state == 100) {
        frontend_screen_main_menu();
    }

    base = (s16 *)GP32(0x120C);
    if (*(s32 *)(base + 0x0C) < 0x8CA1) {
        if (*((s8 *)base + 6) != 0) {
            *((u8 *)base + 6) = 0;
        }
        if (*((s8 *)base + 7) != 0) {
            ui_sprite_slots_clear(0);
            base = (s16 *)GP32(0x120C);
            *((u8 *)base + 7) = 0;
            *(s32 *)(base + 0x0C) = 0;
        }
        if (is_popup) {
            GP16(0x1304) = 0;
            base[2] = D_0022871E;
            ui_pad_poll();
            base = (s16 *)GP32(0x120C);
            if (base[0] == 0x6A4) {
                pad_id = (base[0x62] == 1) ? 0 : -1;
            } else {
                pad_id = (D_0022871A == 1) ? 0 : -1;
            }
            res = ui_dialog_prompt(0, 0x70, ui_string_get(0xFA4), &D_0022AC7D, pad_id);
            ui_pad_update_repeat();
            base = (s16 *)GP32(0x120C);
            if (res != -1) {
                if (res == 0) {
                    D_0022871E = 0;
                    D_00228720 = 0;
                } else {
                    *((u8 *)base + 0x978) = 1;
                    base[2] = 800;
                    if (base[0] == 100) {
                        D_0022871E = 100;
                        D_00228720 = 1;
                    }
                }
            }
            goto after_trans;
        }
        if (base[2] == -1 || (s16)GP16(0x1304) != 0) {
            if (*((s8 *)base + 8) != *((s8 *)base + 9)) {
                *((s8 *)base + 9) = *((s8 *)base + 8);
                audio_play_ui_sfx(0x46, -1);
            }
            goto after_trans;
        }
        if (base[2] == 0 && base[1] == -1) {
            base[2] = -1;
            goto after_trans;
        }
        if ((base[0] != 700 || base[2] != 0 || base[0x62] == 0) && (base[0] != 100 || base[2] != 800)) {
            audio_play_ui_sfx(0x48, -1);
        }
    } else {
        i = (s32)D_00228721 + 1;
        if (i < 0) i += 4;
        else if (i > 3) i -= 4;
        D_00228721 = (u8)i;
        *(s32 *)(base + 0x0C) = 0;
        if (D_00228721 < 4) {
            frontend_build_race_roster(1);
            base = (s16 *)GP32(0x120C);
            base[2] = 0x7B6;
        } else {
            *(s32 *)(base + 0x0C) = 0;
            *((u8 *)base + 0xAFC) = 0xFE;
            base[2] = 600;
        }
    }

    GP16(0x1304) = -1;
    GP32(0x1300) = 0;
    base = (s16 *)GP32(0x120C);
    base[0x68] = -0x1000;
    *((u8 *)base + 0xD2) = 1;

after_trans:
    base = (s16 *)GP32(0x120C);
    if (*((s8 *)base + 0x0C) != 0) {
        *((u8 *)base + 0x0C) = 0;
        audio_play_ui_sfx(0x47, -1);
    }
    base = (s16 *)GP32(0x120C);
    if (base[5] > 0) {
        base[5] -= (s16)GP32(0xBC4) * 2;
        if (base[5] < 0) base[5] = 0;
    }
    if (base[0x68] < 0x400) {
        base[0x68] += (s16)GP32(0xBC4) * 5;
        if (base[0x68] > 0x400) base[0x68] = 0x400;
    }

    *((u8 *)base + 0xF9) = 0;
    if (base[0] != 1000) {
        num_p = (base[0] == 0x6A4) ? (u16)base[0x62] : (u16)D_0022871A;
        if (base[0] < 900) {
            x_msg = 0x96;
            y_msg = 0x55;
        } else {
            x_msg = 0xFE;
            y_msg = 0xBE;
        }
        if ((s16)num_p > 0 && pad_get_type(0) < 2 && base[0] != 2000 &&
            (num_p != 2 || *((u8 *)base + 0x461) != 2 || base[0] != 0x4B0)) {
            sprintf(msg0, D_001E893C, ui_string_get((pad_get_type(0) == -1) + 0xFA2));
            ui_draw_button_box(1, msg0, x_msg, y_msg);
        }
        base = (s16 *)GP32(0x120C);
        state = base[0];
        if (num_p == 2 && pad_get_type(1) < 2 &&
            state != 100 && state != 600 && state != 400 && state != 700 &&
            state != 500 && state != 800 && state != 0x76C &&
            state != 2000 && state != 900 && state != 0x640) {
            if (*((u8 *)base + 0x461) != 2 || state != 0x4B0) {
                sprintf(msg1, D_001E8940, ui_string_get((pad_get_type(1) == -1) + 0xFA2));
                ui_draw_button_box(1, msg1, x_msg, y_msg + 0x24);
            }
            *((u8 *)GP32(0x120C) + 0xF9) = 1;
        }
    }

    base = (s16 *)GP32(0x120C);
    *(s32 *)(base + 0x0E) += (s32)GP32(0xBC4);
    if (base[0] == 100) {
        *(s32 *)(base + 0x0C) += (s32)GP32(0xBC4);
    }

    text_flush_queued();
    base = (s16 *)GP32(0x120C);
    if (*((s8 *)base + 0x22) != 0) {
        if (*((s8 *)base + 0x22) == 1) {
            base[0x10] += 1;
            i = (s32)((f32)D_0022A03E * ((f32)base[0x10] / 120.0f));
            if (i < 1) i = 1;
            audio_set_ch2_volume(i);
            base = (s16 *)GP32(0x120C);
            if (base[0x10] == 0x78) {
                *((u8 *)base + 0x22) = 0;
            }
        } else {
            base[0x10] -= 1;
            audio_set_ch2_volume((s32)((f32)D_0022A03E * ((f32)base[0x10] / 120.0f)));
            base = (s16 *)GP32(0x120C);
            if (base[0x10] == 0) {
                if (stream_music_is_active() != 0) {
                    audio_stop_music_stream();
                }
                *((u8 *)GP32(0x120C) + 0x22) = 0;
            }
        }
    }

    if ((s16)GP16(0x1304) != 0) {
        gs_ot_select_layer(*(s32 *)(GP32(-0x6648) + 0x2344) - 1);
        gs_ot_set_mode(2, 0.0f);
        gs_ctx = GP32(-0x7B50);
        *(u64 *)(gs_ctx + 0x290) = 0x00DF000001FF0000ULL;
        *(u64 *)(gs_ctx + 0x330) |= 0x400ULL;
        *(u64 *)(gs_ctx + 0x350) = 0x00DF000001FF0000ULL;
        *(u64 *)(gs_ctx + 0x3F0) |= 0x400ULL;
        prim_set_viewport(0, 0, 0x200, 0x1C0);
        render_flush_dirty_state();
        gs_ctx = GP32(-0x7B50);
        if (*(s32 *)(gs_ctx + 0x608) != 0) {
            gs_ot_add_copy(*(s32 *)(gs_ctx + 0x574), *(s32 *)((u8 *)(gs_ctx) + 0x608));
            gs_ctx = GP32(-0x7B50);
            *(s32 *)(gs_ctx + 0x610) += *(s32 *)(gs_ctx + 0x608);
            gs_ctx = GP32(-0x7B50);
            *(s32 *)(gs_ctx + 0x574) = *(s32 *)(gs_ctx + 0x570) + *(s32 *)(gs_ctx + 0x614) * 160000 + *(s32 *)(gs_ctx + 0x610) * 16;
            *(s32 *)(GP32(-0x7B50) + 0x608) = 0;
        }
        alpha = (s32)GP32(0x1300);
        if (alpha <= 0) alpha = 1;
        else if (alpha > 0x100) alpha = 0x100;
        if ((s16)GP16(0x1304) < 0) {
            alpha = -alpha;
        } else {
            alpha = alpha - 0x101;
        }
        ui_draw_rect(0, 0, 0, 0, 0, 0x200, 0x1C0, alpha);
    }

    GP32(0x1210) += 1;
}
