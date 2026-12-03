/* @orig func_00197E60 0x00197E60 */
#include "ps2types.h"

extern void ui_select_bimg(s32);
extern void ui_load_gimg_to_slot(s32, s32, s32, s32, s32, s32);
extern void ui_draw_wave_background(s32);
extern void ui_draw_help_banner(s32, u32, s32, s32, s32, s32);
extern void ui_sprite_set_color(f32 a, f32 b, f32 c, f32 d);
extern void ui_draw_sprite_quad(f32 f12, f32 f13, f32 f14, f32 f15, f32 f16, s32 s0);
extern void ui_text_set_shadow(f32 val1, f32 val2);
extern void ui_text_select_font(s32);
extern void ui_text_draw(s32, s32, s32, void *, s32, s32, s32);
extern void text_set_advance_scale(f32 value);
extern void text_set_scale_xy(f32 param1, f32 param2);
extern s32 frontend_find_cup_entry(s32);
extern void *ui_string_get(s32);
extern void ui_text_draw_time(s32, s32, s32, s32, s32, s32);
extern void ui_text_draw_int(s32, s32, s32, u32, s32, s32, s32);
extern void sprintf(void *, void *, ...);
extern void ui_pad_poll(void);
extern s32 ui_pad_button_hit(s32, s32, s32);
extern u16 frontend_advance_state(void);
extern void ui_pad_update_repeat(void);

extern u8 D_0022871A;
extern u8 D_0022871C;
extern s8 D_00228888;
extern u8 D_00228704[];
extern u8 D_0022870F[];
extern u8 D_001E8C60[];
extern u8 D_001E8C68[];

void frontend_screen_cup_results(void) {
    s32 iVar1;
    u16 uVar2;
    s32 iVar3;
    void *uVar4;
    s32 lVar5;
    s32 iVar6;
    s32 uVar7;
    u8 auStack_10[16];

    iVar1 = GP32(0x120C);
    if (D_0022871A == 2) {
        uVar7 = -1;
    } else {
        uVar7 = 0;
    }
    if (*(s8 *)(iVar1 + 6) != 0) {
        ui_select_bimg(0x10);
        ui_load_gimg_to_slot(3, 0, 0xA0, 0x30, 4, 4);
        *(u16 *)(iVar1 + 0xC4) = 0xFFFF;
        *(s16 *)(iVar1 + 0x968) = 6;
    }
    ui_draw_wave_background(0x800);
    ui_draw_help_banner(0, (u32)GP32(0x13D4), 0x21, 400, 0x24, 0x1DA);
    ui_sprite_set_color(0.0f, 0.0f, 0.45f, 0.45f);
    ui_draw_sprite_quad((f32)(GP32(-0x4B28) - 0x34), (f32)(GP32(-0x4B50) - 100), (f32)(GP32(-0x4B28) + 0x37),
                  (f32)(GP32(-0x4B50) - 0x50), 0.0f, 0);
    if (D_0022871A > 1) {
        ui_draw_sprite_quad((f32)(GP32(-0x4B24) - 0x34), (f32)(GP32(-0x4B50) - 100),
                      (f32)(GP32(-0x4B24) + 0x37), (f32)(GP32(-0x4B50) - 0x50), 0.0f, 0);
    }
    ui_sprite_set_color(0.45f, 0.45f, 0.0f, 0.0f);
    ui_draw_sprite_quad((f32)(GP32(-0x4B28) - 0x34), (f32)(GP32(-0x4B50) - 0x50), (f32)(GP32(-0x4B28) + 0x37),
                  (f32)(GP32(-0x4B30) + 0x3C), 0.0f, 0);
    if (D_0022871A > 1) {
        ui_draw_sprite_quad((f32)(GP32(-0x4B24) - 0x34), (f32)(GP32(-0x4B50) - 0x50),
                      (f32)(GP32(-0x4B24) + 0x37), (f32)(GP32(-0x4B30) + 0x3C), 0.0f, 0);
    }
    ui_sprite_set_color(1.0f, 1.0f, 1.0f, 1.0f);
    ui_text_set_shadow(2.0f, 0.75f);
    ui_text_select_font(1);
    ui_text_draw(200, 200, 0x32, D_00228704, GP32(-0x4B28), GP32(-0x4B50) - 0x48, 1);
    if (D_0022871A > 1) {
        ui_text_draw(0xE0, 0x70, 5, D_0022870F, GP32(-0x4B24), GP32(-0x4B50) - 0x48, 1);
    }
    ui_text_select_font(4);
    text_set_advance_scale(1.18f);
    text_set_scale_xy(1.0f, 1.1f);
    iVar3 = frontend_find_cup_entry(0);
    ui_text_draw(200, 200, 0x32,
                  *(void **)(&GP8(-0x6A70) + (u32)(&GP8(0xA82))[iVar3 * 8] * 0x1C),
                  GP32(-0x4B28), GP32(-0x4B50) - 0x2F, 1);
    if (D_0022871A > 1) {
        iVar3 = frontend_find_cup_entry(1);
        ui_text_draw(0xE0, 0x70, 5,
                      *(void **)(&GP8(-0x6A70) + (u32)(&GP8(0xA82))[iVar3 * 8] * 0x1C),
                      GP32(-0x4B24), GP32(-0x4B50) - 0x2F, 1);
    }
    iVar6 = *(s16 *)(iVar1 + 0x968) + 0x42;
    ui_text_select_font(0);
    text_set_scale_xy(1.05f, GPF32(-0x5D40) * 1.05f);
    ui_text_set_shadow(2.0f, 1.0f);
    iVar3 = GP32(-0x4B50);
    if (D_00228888 == 0) {
        if (iVar3 < iVar6) {
            uVar4 = ui_string_get(0xB8B);
            ui_text_draw(0xE0, 0xE0, 10, uVar4, GP32(-0x4B2C), iVar3, 2);
            ui_text_draw_time(0xE6, 0xE6, 0xE6, GP32(-0x4B28) - 0x1E, GP32(-0x4B50), GP32(0xC20) / 0xC);
            if (D_0022871A > 1) {
                ui_text_draw_time(0xE6, 0xE6, 0xE6, GP32(-0x4B24) - 0x1E, GP32(-0x4B50), GP32(0xC7C) / 0xC);
            }
        }
        iVar3 = GP32(-0x4B4C);
        if (iVar3 < iVar6) {
            uVar4 = ui_string_get(0xB8C);
            ui_text_draw(0xE0, 0xE0, 10, uVar4, GP32(-0x4B2C), iVar3, 2);
            ui_text_draw_time(0xE6, 0xE6, 0xE6, GP32(-0x4B28) - 0x1E, GP32(-0x4B4C), GP32(0xC24) / 0xC);
            if (D_0022871A > 1) {
                ui_text_draw_time(0xE6, 0xE6, 0xE6, GP32(-0x4B24) - 0x1E, GP32(-0x4B4C), GP32(0xC80) / 0xC);
            }
        }
        iVar3 = GP32(-0x4B48);
        if (iVar3 < iVar6) {
            uVar4 = ui_string_get(0xB88);
            ui_text_draw(0xE0, 0xE0, 10, uVar4, GP32(-0x4B2C), iVar3, 2);
            ui_text_draw_int(0xE6, 0xE6, 0xE6, (u32)GP32(0xC2C), GP32(-0x4B28), GP32(-0x4B48), 1);
            if (D_0022871A > 1) {
                ui_text_draw_int(0xE6, 0xE6, 0xE6, (u32)GP32(0xC88), GP32(-0x4B24), GP32(-0x4B48), 1);
            }
        }
        iVar3 = GP32(-0x4B44);
        if (iVar3 < iVar6) {
            uVar4 = ui_string_get(0xB87);
            ui_text_draw(0xE0, 0xE0, 10, uVar4, GP32(-0x4B2C), iVar3, 2);
            ui_text_draw_int(0xE6, 0xE6, 0xE6, (u32)GP32(0xC28), GP32(-0x4B28), GP32(-0x4B44), 1);
            if (D_0022871A > 1) {
                ui_text_draw_int(0xE6, 0xE6, 0xE6, (u32)GP32(0xC84), GP32(-0x4B24), GP32(-0x4B44), 1);
            }
        }
        iVar3 = GP32(-0x4B40);
        if (iVar3 < iVar6) {
            uVar4 = ui_string_get(0xB8A);
            ui_text_draw(0xE0, 0xE0, 10, uVar4, GP32(-0x4B2C), iVar3, 2);
            ui_text_draw_int(0xE6, 0xE6, 0xE6, (u32)GP32(0xC34), GP32(-0x4B28), GP32(-0x4B40), 1);
            if (D_0022871A > 1) {
                ui_text_draw_int(0xE6, 0xE6, 0xE6, (u32)GP32(0xC90), GP32(-0x4B24), GP32(-0x4B40), 1);
            }
        }
        iVar3 = GP32(-0x4B3C);
        if (D_0022871A == 1 && iVar3 < iVar6) {
            uVar4 = ui_string_get(0xB90);
            ui_text_draw(0xE0, 0xE0, 10, uVar4, GP32(-0x4B2C), iVar3, 2);
            sprintf(auStack_10, D_001E8C60, *(u32 *)(GP32(0xAD0) + 0x3C), *(u32 *)(GP32(0xAD0) + 0x38));
            text_set_advance_scale(1.3f);
            ui_text_draw(0xE6, 0xE6, 0xE6, auStack_10, GP32(-0x4B28), GP32(-0x4B3C), 1);
            text_set_advance_scale(1.1f);
            if (D_0022871A > 1) {
                ui_text_draw_time(0xE6, 0xE6, 0xE6, GP32(-0x4B24) - 0x2C, GP32(-0x4B3C), *(s32 *)(GP32(0xAD0) + 0x38));
                sprintf(auStack_10, D_001E8C68, -3);
                ui_text_draw(0xE6, 0xE6, 0xE6, auStack_10, GP32(-0x4B24) + 0x1A, GP32(-0x4B3C), 0);
            }
        }
        iVar3 = GP32(-0x4B38);
        if (iVar3 < iVar6) {
            uVar4 = ui_string_get(0xB8D);
            ui_text_draw(0xE0, 0xE0, 10, uVar4, GP32(-0x4B2C), iVar3, 2);
            if (GP32(0xC00) == -1) {
                ui_text_draw_int(0xE6, 0xE6, 0xE6, (u32)(GP32(0xBE0) / 0xC), GP32(-0x4B28), GP32(-0x4B38), 1);
            } else if (GP32(0xC00) == -2) {
                ui_text_draw_time(0xE6, 0xE6, 0xE6, GP32(-0x4B28) - 0x1E, GP32(-0x4B38), GP32(0xBE0) / 0xC);
            } else if (GP32(0xC00) == -3) {
                sprintf(auStack_10, D_001E8C60, GP32(0xBE0) / 0xC, GP32(0xC3C) / 0xC);
                text_set_advance_scale(1.3f);
                ui_text_draw(0xE6, 0xE6, 0xE6, auStack_10, GP32(-0x4B28), GP32(-0x4B38), 1);
                text_set_advance_scale(1.1f);
            } else {
                ui_text_draw_time(0xE6, 0xE6, 0xE6, GP32(-0x4B28) - 0x2C, GP32(-0x4B38), GP32(0xBE0) / 0xC);
                sprintf(auStack_10, D_001E8C68, GP32(0xC00));
                ui_text_draw(0xE6, 0xE6, 0xE6, auStack_10, GP32(-0x4B28) + 0x1A, GP32(-0x4B38), 0);
            }
            if (D_0022871A > 1) {
                if (GP32(0xC5C) == -1) {
                    ui_text_draw_int(0xE6, 0xE6, 0xE6, (u32)(GP32(0xC3C) / 0xC), GP32(-0x4B24), GP32(-0x4B38), 1);
                } else if (GP32(0xC5C) == -2) {
                    ui_text_draw_time(0xE6, 0xE6, 0xE6, GP32(-0x4B24) - 0x1E, GP32(-0x4B38), GP32(0xC3C) / 0xC);
                } else {
                    ui_text_draw_time(0xE6, 0xE6, 0xE6, GP32(-0x4B24) - 0x2C, GP32(-0x4B38), GP32(0xC3C) / 0xC);
                    sprintf(auStack_10, D_001E8C68, GP32(0xC5C));
                    ui_text_draw(0xE6, 0xE6, 0xE6, auStack_10, GP32(-0x4B24) + 0x1A, GP32(-0x4B38), 0);
                }
            }
        }
        iVar3 = GP32(-0x4B34);
        if (D_0022871C > 1) {
            if (iVar3 < iVar6) {
                uVar4 = ui_string_get(0xB8E);
                ui_text_draw(0xE0, 0xE0, 10, uVar4, GP32(-0x4B2C), iVar3, 2);
                if (GP32(0xC04) == -1) {
                    ui_text_draw_int(0xE6, 0xE6, 0xE6, (u32)(GP32(0xBE4) / 0xC), GP32(-0x4B28), GP32(-0x4B34), 1);
                } else if (GP32(0xC04) == -2) {
                    ui_text_draw_time(0xE6, 0xE6, 0xE6, GP32(-0x4B28) - 0x1E, GP32(-0x4B34), GP32(0xBE4) / 0xC);
                } else if (GP32(0xC04) == -3) {
                    sprintf(auStack_10, D_001E8C60, GP32(0xBE4) / 0xC, GP32(0xC40) / 0xC);
                    text_set_advance_scale(1.3f);
                    ui_text_draw(0xE6, 0xE6, 0xE6, auStack_10, GP32(-0x4B28), GP32(-0x4B34), 1);
                    text_set_advance_scale(1.1f);
                } else {
                    ui_text_draw_time(0xE6, 0xE6, 0xE6, GP32(-0x4B28) - 0x2C, GP32(-0x4B34), GP32(0xBE4) / 0xC);
                    sprintf(auStack_10, D_001E8C68, GP32(0xC04));
                    ui_text_draw(0xE6, 0xE6, 0xE6, auStack_10, GP32(-0x4B28) + 0x1A, GP32(-0x4B34), 0);
                }
                if (D_0022871A > 1) {
                    if (GP32(0xC60) == -1) {
                        ui_text_draw_int(0xE6, 0xE6, 0xE6, (u32)(GP32(0xC40) / 0xC), GP32(-0x4B24), GP32(-0x4B34), 1);
                    } else if (GP32(0xC60) == -2) {
                        ui_text_draw_time(0xE6, 0xE6, 0xE6, GP32(-0x4B24) - 0x1E, GP32(-0x4B34), GP32(0xC40) / 0xC);
                    } else {
                        ui_text_draw_time(0xE6, 0xE6, 0xE6, GP32(-0x4B24) - 0x2C, GP32(-0x4B34), GP32(0xC40) / 0xC);
                        sprintf(auStack_10, D_001E8C68, GP32(0xC60));
                        ui_text_draw(0xE6, 0xE6, 0xE6, auStack_10, GP32(-0x4B24) + 0x1A, GP32(-0x4B34), 0);
                    }
                }
            }
            iVar3 = GP32(-0x4B30);
            if (D_0022871C > 2 && iVar3 < iVar6) {
                uVar4 = ui_string_get(0xB8F);
                ui_text_draw(0xE0, 0xE0, 10, uVar4, GP32(-0x4B2C), iVar3, 2);
                if (GP32(0xC08) == -1) {
                    ui_text_draw_int(0xE6, 0xE6, 0xE6, (u32)(GP32(0xBE8) / 0xC), GP32(-0x4B28), GP32(-0x4B30), 1);
                } else if (GP32(0xC08) == -2) {
                    ui_text_draw_time(0xE6, 0xE6, 0xE6, GP32(-0x4B28) - 0x1E, GP32(-0x4B30), GP32(0xBE8) / 0xC);
                } else if (GP32(0xC08) == -3) {
                    sprintf(auStack_10, D_001E8C60, GP32(0xBE8) / 0xC, GP32(0xC44) / 0xC);
                    text_set_advance_scale(1.3f);
                    ui_text_draw(0xE6, 0xE6, 0xE6, auStack_10, GP32(-0x4B28), GP32(-0x4B30), 1);
                    text_set_advance_scale(1.1f);
                } else {
                    ui_text_draw_time(0xE6, 0xE6, 0xE6, GP32(-0x4B28) - 0x2C, GP32(-0x4B30), GP32(0xBE8) / 0xC);
                    sprintf(auStack_10, D_001E8C68, GP32(0xC08));
                    ui_text_draw(0xE6, 0xE6, 0xE6, auStack_10, GP32(-0x4B28) + 0x1A, GP32(-0x4B30), 0);
                }
                if (D_0022871A > 1) {
                    if (GP32(0xC64) == -1) {
                        ui_text_draw_int(0xE6, 0xE6, 0xE6, (u32)(GP32(0xC44) / 0xC), GP32(-0x4B24), GP32(-0x4B30), 1);
                    } else if (GP32(0xC64) == -2) {
                        ui_text_draw_time(0xE6, 0xE6, 0xE6, GP32(-0x4B24) - 0x1E, GP32(-0x4B30), GP32(0xC44) / 0xC);
                    } else {
                        ui_text_draw_time(0xE6, 0xE6, 0xE6, GP32(-0x4B24) - 0x2C, GP32(-0x4B30), GP32(0xC44) / 0xC);
                        sprintf(auStack_10, D_001E8C68, GP32(0xC64));
                        ui_text_draw(0xE6, 0xE6, 0xE6, auStack_10, GP32(-0x4B24) + 0x1A, GP32(-0x4B30), 0);
                    }
                }
            }
        }
    } else {
        if (iVar3 < iVar6) {
            uVar4 = ui_string_get(0xB88);
            ui_text_draw(0xE0, 0xE0, 10, uVar4, GP32(-0x4B2C), iVar3, 2);
            ui_text_draw_int(0xE6, 0xE6, 0xE6, (u32)GP32(0xC2C), GP32(-0x4B28), GP32(-0x4B50), 1);
            if (D_0022871A > 1) {
                ui_text_draw_int(0xE6, 0xE6, 0xE6, (u32)GP32(0xC88), GP32(-0x4B24), GP32(-0x4B50), 1);
            }
        }
        iVar3 = GP32(-0x4B4C);
        if (iVar3 < iVar6) {
            uVar4 = ui_string_get(0xB87);
            ui_text_draw(0xE0, 0xE0, 10, uVar4, GP32(-0x4B2C), iVar3, 2);
            ui_text_draw_int(0xE6, 0xE6, 0xE6, (u32)GP32(0xC28), GP32(-0x4B28), GP32(-0x4B4C), 1);
            if (D_0022871A > 1) {
                ui_text_draw_int(0xE6, 0xE6, 0xE6, (u32)GP32(0xC84), GP32(-0x4B24), GP32(-0x4B4C), 1);
            }
        }
        iVar3 = GP32(-0x4B48);
        if (iVar3 < iVar6) {
            uVar4 = ui_string_get(0xB91);
            ui_text_draw(0xE0, 0xE0, 10, uVar4, GP32(-0x4B2C), iVar3, 2);
            ui_text_draw_int(0xE6, 0xE6, 0xE6, (u32)GP32(0xC30), GP32(-0x4B28), GP32(-0x4B48), 1);
            if (D_0022871A > 1) {
                ui_text_draw_int(0xE6, 0xE6, 0xE6, (u32)GP32(0xC8C), GP32(-0x4B24), GP32(-0x4B48), 1);
            }
        }
        iVar3 = GP32(-0x4B44);
        if (iVar3 < iVar6) {
            uVar4 = ui_string_get(0xB8C);
            ui_text_draw(0xE0, 0xE0, 10, uVar4, GP32(-0x4B2C), iVar3, 2);
            ui_text_draw_time(0xE6, 0xE6, 0xE6, GP32(-0x4B28) - 0x1E, GP32(-0x4B44), GP32(0xC24) / 0xC);
            if (D_0022871A > 1) {
                ui_text_draw_time(0xE6, 0xE6, 0xE6, GP32(-0x4B24) - 0x1E, GP32(-0x4B44), GP32(0xC80) / 0xC);
            }
        }
    }
    ui_text_set_shadow(0.0f, 0.0f);
    ui_pad_poll();
    lVar5 = ui_pad_button_hit(0x40, uVar7, 1);
    if (lVar5 != 0) {
        uVar2 = frontend_advance_state();
        *(u16 *)(iVar1 + 4) = uVar2;
    }
    ui_pad_update_repeat();
    if (*(s16 *)(iVar1 + 0x968) < 0x168) {
        *(s16 *)(iVar1 + 0x968) += GP16(0xBC4);
        if (*(s16 *)(iVar1 + 0x968) > 0x168) {
            *(s16 *)(iVar1 + 0x968) = 0x168;
        }
    }
}
