/* @orig func_00167C20 0x00167C20 */
#include "ps2types.h"

extern void text_set_advance_scale(f32 f12);
extern void memcard_boot_format_msg(u32 a0, u32 a1, s32 a2, u32 a3);
extern void memcard_boot_draw_prompt(void *a0);
extern void ui_pad_poll(void);
extern s32 ui_pad_button_hit(s32 a0, s32 a1, s32 a2);
extern void ui_pad_update_repeat(void);
extern void memcard_ui_poll_state(void);
extern void memcard_ui_update_dialogs(s32 a0);
extern void gfx_clear_screen(f32 f12, f32 f13, f32 f14);
extern void ui_draw_wave_background(s32 a0);
extern void ui_draw_rect(s32 a0, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7);
extern void ui_text_draw_wrapped(s32 a0, s32 a1, s32 a2, u32 a3, s32 a4, s32 a5, s32 a6, s32 a7, u32 a8);
extern void ui_text_set_shadow(f32 f12, f32 f13);
extern void audio_cmd_sync_and_flush(void);
extern void audio_set_output_mode(s32 a0);
extern void audio_set_ch1_volume(s32 a0);
extern void audio_set_ch2_volume(s32 a0);
extern void audio_set_ch4_volume(s32 a0);
extern void audio_set_ch5_volume(s32 a0);
extern void memcard_request_rescan(void);

extern volatile u8 D_00228640;
extern volatile u8 D_0022AC7E;
extern volatile u32 D_0022AC80;
extern volatile s8 D_0022B1CC;
extern volatile s8 D_0022B1D9;
extern volatile u8 D_0022B1DA;
extern volatile s8 D_0022B1DB;

/* Handles memory card status dialogs, confirmation prompts, and UI overlay rendering. */
s32 memcard_boot_screen_update(void) {
    u32 s;
    s32 dt = GP32(0xbc4);

    if (dt < 10) {
        dt = 10;
    } else if (dt >= 0x29) {
        dt = 0x28;
    }
    GP32(0xbc4) = dt;

    GP32(0xbc8) = GP32(0xbc8) + 0x14;
    memcard_ui_poll_state();

    if ((s32)GP32(0xbc8) >= 0x79e && GP32(0x990) == GP32(0x968)) {
        s8 cc = D_0022B1CC;
        if (cc == 1) {
            memcard_ui_update_dialogs(0);
            s = GP32(0x120c);
            if (*(s32 *)(s + 0xc8) == 0) {
                if (D_0022B1D9 == 0) {
                    s8 db = D_0022B1DB;
                    if (db == -4) {
                        GP32(0x990) = GP32(0x980);
                    } else if (db == -6) {
                        if (*(s32 *)(s + 0xcc) == 0) {
                            D_00228640 = 2;
                        }
                        GP32(0x990) = GP32(0x978);
                    }
                }
            } else {
                s8 d9 = D_0022B1D9;
                if (d9 == -2) {
                    memcard_boot_format_msg(GP32(0x974), GP32(0x98c), *(s32 *)(*(u32 *)(s + 0x994) + 0xc) - 2, *(u32 *)(s + 0x9e0));
                    GP32(0x990) = GP32(0x98c);
                } else if (d9 == -8) {
                    memcard_boot_format_msg(GP32(0x97c), GP32(0x98c), *(s32 *)(*(u32 *)(s + 0x994) + 0xc) - 2, *(u32 *)(s + 0x9e0));
                    GP32(0x990) = GP32(0x98c);
                } else if (d9 == -7) {
                    if (*(s32 *)(s + 0xc8) != 0) {
                        D_0022B1D9 = 4;
                        *(s32 *)(s + 0xc8) = 0;
                    }
                }
            }
        } else if (cc == -1) {
            GP32(0x990) = GP32(0x970);
        } else if (cc == 0) {
            memcard_boot_format_msg(GP32(0x96c), GP32(0x98c), *(s32 *)(GP32(0x120c) + 0x9e0), 0);
            GP32(0x990) = GP32(0x98c);
        }
    }

    s = GP32(0x120c);
    if (*(s32 *)(s + 0xcc) != 0 && GP32(0x990) != GP32(0x968)) {
        D_00228640 = 0;
        D_0022AC80 = 0xffffffff;
        D_0022AC7E = 2;
        D_0022B1DB = 0;
        D_0022B1DA = 0;
        D_0022B1D9 = 0;
        GP32(0xbc8) = 0;
        D_0022B1CC = 0;
        *(s32 *)(s + 0xc8) = 1;
        *(s32 *)(GP32(0x120c) + 0xcc) = 0;
        GP32(0x990) = GP32(0x968);
        memcard_request_rescan();
    }

    gfx_clear_screen(0.0f, 0.0f, 0.0f);
    ui_pad_poll();
    ui_draw_wave_background(0x800);

    if (GP32(0x990) != 0) {
        ui_text_set_shadow(1.0f, 1.0f);
        text_set_advance_scale(1.05f);
        ui_text_draw_wrapped(0xa0, 0xa0, 5, GP32(0x990), 0x68, 0x78, 0x198, 0x1c0, 1);
        text_set_advance_scale(1.0f);
        ui_text_set_shadow(0.0f, 0.0f);

        if (GP32(0x990) != GP32(0x968)) {
            memcard_boot_draw_prompt((void *)(ps2_gp - 0x664c));
            if (ui_pad_button_hit(0x40, -1, 1) != 0) {
                if (GP8(-0x664c) != 0) {
                    audio_cmd_sync_and_flush();
                    return 0;
                }
                D_00228640 = 0;
                s = GP32(0x120c);
                D_0022AC80 = 0xffffffff;
                D_0022AC7E = 2;
                D_0022B1DB = 0;
                D_0022B1DA = 0;
                D_0022B1D9 = 0;
                GP32(0xbc8) = 0;
                D_0022B1CC = 0;
                *(s32 *)(s + 0xc8) = 1;
                GP32(0x990) = GP32(0x968);
                audio_set_ch2_volume(0x38);
                audio_set_ch1_volume(0x4b);
                audio_set_ch4_volume(0x4b);
                audio_set_ch5_volume(0x40);
                audio_set_output_mode(1);
                GP8(-0x664c) = 1;
                audio_cmd_sync_and_flush();
            } else if (ui_pad_button_hit(0x8000, -1, 1) != 0) {
                if (GP8(-0x664c) != 0) {
                    GP8(-0x664c) = 0;
                    audio_cmd_sync_and_flush();
                }
            } else if (ui_pad_button_hit(0x2000, -1, 1) != 0) {
                if (GP8(-0x664c) == 0) {
                    GP8(-0x664c) = 1;
                    audio_cmd_sync_and_flush();
                }
            }
        } else {
            ui_draw_rect(0, 0, 0, 0x14, 0x186, 0x12c, 0x1ae, 0);
        }
    }

    ui_pad_update_repeat();
    return 1;
}
