/* @orig func_001948B0 0x001948B0 */
#include "ps2types.h"

extern void ui_select_bimg(s32);
extern s32 ui_load_timg_to_slot(s32, s32);
extern void ui_load_cimg_to_slot(u8, u8);
extern void ui_draw_wave_background(s32);
extern void ui_highlight_pulse(s32 *, s32 *, s32 *, s32);
extern void ui_pad_poll(void);
extern void ui_draw_help_banner(s32, u32, s32, s32, s32, s32);
extern void ui_draw_sprite_clipped(u8, s32, s32, s32, s8);
extern s32 ui_pad_button_hit(u32 mask, s32 slot, s32 param_3);
extern void ui_text_select_font(s32);
extern void ui_text_set_alpha(f32 param_1);
extern void *ui_string_get(s32);
extern void ui_text_draw(s32, s32, s32, void *, s32, s32, s32);
extern void ui_draw_frame_border(s32, s32, s32, s32, s32, s32, s32, s32);
extern void frontend_draw_3d_icon(s32 param_1, s32 param_2, f32 offsetX, f32 offsetY);
extern s8 frontend_is_track_unlocked(u32, u32);
extern void particle_sys_render(void *view);
extern void prim_set_viewport_from_cam(s32);
extern void ui_draw_button_box(s32, void *, s32, s32);
extern void frontend_render_3d_preview(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, s32 arg6, s32 arg7);
extern void ui_draw_record_card(f32, s32, s32, s32, s32, void *, void *, void *, s32);
extern void ui_text_set_shadow(f32 val1, f32 val2);
extern void ui_text_set_outline(f32 param);
extern void text_set_scale_xy(f32 param1, f32 param2);
extern void audio_play_ui_sfx(s32, s32);
extern void ui_pad_update_repeat(void);
extern void frontend_build_race_roster(s32);

extern u8 D_0022871A;
extern s8 D_0022871B;
extern s8 D_00228886;
extern s8 D_00228887;
extern s8 D_00228888;
extern s8 D_0022888A;
extern u8 D_002288B0;
extern s8 D_002288B1;
extern u8 D_002288B2;
extern u8 D_002288B3;
extern u8 D_002288B4;
extern u8 D_002288B5;
extern u8 D_002288B6;
extern u8 D_002288B7;
extern u8 D_002288B8;
extern u8 D_0022A048;
extern s8 D_0022A049;
extern u8 D_0022870E;
extern u8 D_00228719;
extern u8 D_002288BC[];
extern u8 D_002293BC[];
extern u8 D_001E8C50[];
extern u8 D_0022A04C[];
extern u8 D_0022A560[];

static inline u32 pack_lock_rgba(const f32 c[4]) {
    f32 r = (c[0] <= 1.0f) ? c[0] : 1.0f;
    f32 g = (c[1] <= 1.0f) ? c[1] : 1.0f;
    f32 b = (c[2] <= 1.0f) ? c[2] : 1.0f;
    f32 a = (c[3] <= 1.0f) ? c[3] : 1.0f;
    u32 ir = (u32)(s32)(255.0f * r) & 0xFFu;
    u32 ig = (u32)(s32)(255.0f * g) & 0xFFu;
    u32 ib = (u32)(s32)(255.0f * b) & 0xFFu;
    u32 ia = (u32)(s32)(255.0f * a) & 0xFFu;
    return (ia << 25) | (ib << 16) | (ig << 8) | ir;
}

static inline void spawn_lock_particles(s32 gp_pos_off) {
    f32 pos[4] __attribute__((aligned(16)));
    f32 col1[4] __attribute__((aligned(16)));
    f32 col2[4] __attribute__((aligned(16)));
    u32 c1, c2;
    s32 cnt;
    u8 *mgr;

    ps2_copy_qword(pos, (const void *)(ps2_gp + gp_pos_off));
    pos[0] = 0.171875f * GPF32(-0x5D44);
    pos[1] = 0.79152733f * GPF32(-0x5D40);
    ps2_copy_qword(col1, (const void *)(ps2_gp + gp_pos_off + 0x10));
    ps2_copy_qword(col2, (const void *)(ps2_gp + gp_pos_off + 0x20));

    col2[3] = 0.09f + 0.001f * (f32)((s32)GP32(0xBD0) % 40);
    c2 = pack_lock_rgba(col2);
    c1 = pack_lock_rgba(col1);
    mgr = (u8 *)GP32(0x33A0);
    cnt = *(s32 *)(mgr + 0x1E00);
    if (cnt < 160) {
        u8 *dst;
        *(s32 *)(mgr + 0x1E00) = cnt + 1;
        dst = (u8 *)GP32(0x33A0) + cnt * 0x30;
        *(u32 *)(dst + 0x10) = c1;
        *(u32 *)(dst + 0x14) = c2;
        ps2_copy_qword(dst, pos);
        *(f32 *)(dst + 0x18) = 0.15625f * GPF32(-0x5D44);
        *(u32 *)(dst + 0x1C) = 0;
        *(u32 *)(dst + 0x20) = 0;
        dst[0x24] = 0;
        dst[0x26] = 0;
        dst[0x25] = 7;
    }

    col2[3] = 0.13f;
    c2 = pack_lock_rgba(col2);
    c1 = pack_lock_rgba(col1);
    mgr = (u8 *)GP32(0x33A0);
    cnt = *(s32 *)(mgr + 0x1E00);
    if (cnt < 160) {
        u8 *dst;
        *(s32 *)(mgr + 0x1E00) = cnt + 1;
        dst = (u8 *)GP32(0x33A0) + cnt * 0x30;
        *(u32 *)(dst + 0x10) = c1;
        *(u32 *)(dst + 0x14) = c2;
        ps2_copy_qword(dst, pos);
        *(f32 *)(dst + 0x18) = 0.0625f * GPF32(-0x5D44);
        *(u32 *)(dst + 0x1C) = 0;
        *(u32 *)(dst + 0x20) = 0;
        dst[0x24] = 0;
        dst[0x26] = 0;
        dst[0x25] = 2;
    }
}

void frontend_screen_track_preview(void) {
    u8 uVar1;
    s32 iVar2;
    u8 bVar3;
    u8 bVar4;
    s8 cVar5;
    s32 iVar6;
    s32 iVar7;
    s32 lVar8;
    void *uVar9;
    s32 iVar10;
    u32 uVar11;
    f32 *pfVar12;
    u32 uVar15;
    s32 uVar21;
    u32 uVar22;
    f32 fVar33;
    s32 iStack_c;
    s32 iStack_8;
    s32 iStack_4;

    iVar2 = GP32(0x120C);
    uVar21 = (D_0022871A == 2) ? -1 : 0;
    if (*(s8 *)(iVar2 + 6) == 0) {
        uVar15 = (D_00228887 == 0) ? ((D_00228888 != 0) ? 3U : 15U) : 13U;
        uVar22 = (D_00228887 == 0) ? ((u32)D_002288B4 + (u32)D_002288B3 * 2) : (u32)D_002288B2;
    } else {
        if (*(s16 *)(iVar2 + 2) == 0x640) {
            D_0022A048 = D_002288B0;
            D_0022A049 = D_002288B1;
        } else if (*(s16 *)(iVar2 + 2) == 0x4B0) {
            for (iVar10 = 0; iVar10 < 8; iVar10++) {
                u8 *dst = &GP8(0xA81) + iVar10 * 8;
                u8 *src = (u8 *)(iVar2 + 0x462 + iVar10 * 8);
                for (iVar6 = 0; iVar6 < 8; iVar6++) dst[iVar6] = src[iVar6];
            }
        }
        D_00228886 = (D_0022871B == 3 || D_0022871B == 8 || D_0022871B == 11);
        s32 b13 = (D_0022871B == 0 || D_0022871B == 5 || D_0022871B == 6 ||
                   D_0022871B == 7 || D_0022871B == 8 || D_0022871B == 13);
        D_00228887 = (!b13 && D_0022871B != 14);
        D_00228888 = (D_0022871B == 5 || D_0022871B == 13);
        ui_select_bimg(D_00228887 ? 10 : 1);
        GP32(0x1308) = (D_00228888 != 0) ? (s32)&GP8(-0x4BC0) : (s32)&GP8(-0x4C00);
        if (D_00228887 == 0) {
            if (D_00228888 == 0) {
                D_002288B3 = D_002288B5;
                D_002288B4 = D_002288B6;
            } else {
                D_002288B3 = D_002288B7;
                D_002288B4 = D_002288B8;
            }
        }
        uVar15 = (D_00228887 == 0) ? ((D_00228888 != 0) ? 3U : 15U) : 13U;
        uVar22 = (D_00228887 == 0) ? ((u32)D_002288B4 + (u32)D_002288B3 * 2) : (u32)D_002288B2;
        iVar10 = (s32)uVar22 - 1;
        if (iVar10 < 0) iVar10 += uVar15;
        else if (iVar10 >= (s32)uVar15) iVar10 -= uVar15;
        *(u8 *)(iVar2 + 0x8F4) = (u8)iVar10;
        uVar11 = uVar22 + 1;
        *(u8 *)(iVar2 + 0x8F7) = (u8)uVar22;
        if ((s32)uVar11 < 0) uVar11 += uVar15;
        else if (uVar11 >= uVar15) uVar11 -= uVar15;
        *(u8 *)(iVar2 + 0x8FA) = (u8)uVar11;
        *(u8 *)(iVar2 + 0x8FD) = 0;
        for (iVar10 = 0; iVar10 < 4; iVar10++) {
            iVar6 = iVar10 * 3 + iVar2;
            *(u8 *)(iVar6 + 0x8F5) = 0;
            *(u8 *)(iVar6 + 0x8F6) = (u8)iVar10;
            if (iVar10 < 3) {
                if (D_00228887 == 0) {
                    ui_load_timg_to_slot(*(s32 *)(GP32(0x1308) + *(u8 *)(iVar6 + 0x8F4) * 4), *(u8 *)(iVar6 + 0x8F6));
                } else {
                    ui_load_cimg_to_slot(*(u8 *)(iVar6 + 0x8F4), *(u8 *)(iVar6 + 0x8F6));
                }
            }
        }
        *(u32 *)(iVar2 + 0x8E8) = 0;
        *(u8 *)(iVar2 + 0x90C) = 0;
        *(u16 *)(iVar2 + 0x90E) = 0;
        *(u8 *)(iVar2 + 0x910) = 0;
        *(s32 *)(iVar2 + 200) = -3000;
        *(u16 *)(iVar2 + 0xC4) = 0;
        *(u8 *)(iVar2 + 0x918) = 0;
    }
    ui_draw_wave_background(0x800);
    ui_highlight_pulse(&iStack_c, &iStack_8, &iStack_4, 2);
    iStack_c <<= 3;
    iStack_8 <<= 3;
    iStack_4 <<= 3;
    ui_pad_poll();
    if (D_00228887 == 0) {
        ui_draw_help_banner(0, (u32)((D_00228888 == 0) ? GP32(0x1404) : GP32(0x140C)), 0x21, 400, 0x24, 0x1DA);
    } else {
        ui_draw_help_banner(0, (u32)GP32(0x1400), 0x21, 400, 0x24, 0x1DA);
    }
    cVar5 = *(s8 *)(iVar2 + 0x90C);
    if (cVar5 < 0) {
        s32 doShift = 0;
        if (*(s16 *)(iVar2 + 0x90E) < -0x76) {
            doShift = 1;
        } else {
            *(s16 *)(iVar2 + 0x90E) += cVar5;
            if (*(s16 *)(iVar2 + 0x90E) < -0x76) {
                if (ui_pad_button_hit(0x2000, 0, 0) != 0) {   /* orig a1 = $zero here, not s0 */
                    *(u8 *)(iVar2 + 0x910) = 1;
                    doShift = 1;
                } else {
                    *(s16 *)(iVar2 + 0x90E) = -0x77;
                }
            }
            if (!doShift) {
                for (iVar10 = 0; iVar10 < 4; iVar10++) {
                    ui_draw_sprite_clipped(*(u8 *)(iVar2 + 0x8F6 + iVar10 * 3), *(s16 *)(iVar2 + 0x90E) + iVar10 * 0x77 + 0x4E, 0x28, 0, D_00228887);
                }
            }
        }
        if (doShift) {
            uVar1 = *(u8 *)(iVar2 + 0x8F6);
            for (s32 k = 0; k < 9; k++) *(u8 *)(iVar2 + 0x8F4 + k) = *(u8 *)(iVar2 + 0x8F7 + k);
            uVar22 = *(u8 *)(iVar2 + 0x8F7);
            *(u8 *)(iVar2 + 0x8FF) = uVar1;
            if (*(s8 *)(iVar2 + 0x910) == 0) {
                for (iVar10 = 0; iVar10 < 3; iVar10++) {
                    ui_draw_sprite_clipped(*(u8 *)(iVar2 + 0x8F6 + iVar10 * 3), iVar10 * 0x77 + 0x4E, 0x28, 0, D_00228887);
                }
                *(u8 *)(iVar2 + 0x90C) = 0;
            } else {
                uVar11 = uVar22 + 2;
                *(s16 *)(iVar2 + 0x90E) += 0x77;
                *(u8 *)(iVar2 + 0x8FE) = 0;
                if ((s32)uVar11 < 0) uVar11 += uVar15;
                else if (uVar11 >= uVar15) uVar11 -= uVar15;
                *(u8 *)(iVar2 + 0x8FD) = (u8)uVar11;
                if (D_00228887 == 0) {
                    ui_load_timg_to_slot(*(s32 *)(GP32(0x1308) + *(u8 *)(iVar2 + 0x8FD) * 4), *(u8 *)(iVar2 + 0x8FF));
                } else {
                    ui_load_cimg_to_slot(*(u8 *)(iVar2 + 0x8FD), *(u8 *)(iVar2 + 0x8FF));
                }
                for (iVar10 = 0; iVar10 < 4; iVar10++) {
                    ui_draw_sprite_clipped(*(u8 *)(iVar2 + 0x8F6 + iVar10 * 3), *(s16 *)(iVar2 + 0x90E) + iVar10 * 0x77 + 0x4E, 0x28, 0, D_00228887);
                }
            }
        }
    } else if (cVar5 < 1) {
        for (iVar10 = 0; iVar10 < 3; iVar10++) {
            ui_draw_sprite_clipped(*(u8 *)(iVar2 + 0x8F6 + iVar10 * 3), iVar10 * 0x77 + 0x4E, 0x28, 0, D_00228887);
        }
    } else {
        s32 doShift = 0;
        if (*(s16 *)(iVar2 + 0x90E) < 0) {
            *(s16 *)(iVar2 + 0x90E) += cVar5;
            if (*(s16 *)(iVar2 + 0x90E) >= 0) {
                if (ui_pad_button_hit(0x8000, 0, 0) != 0) {   /* orig a1 = $zero here, not s0 */
                    *(u8 *)(iVar2 + 0x910) = 1;
                    doShift = 1;
                } else {
                    *(s16 *)(iVar2 + 0x90E) = 0;
                }
            }
            if (!doShift) {
                for (iVar10 = 0; iVar10 < 4; iVar10++) {
                    ui_draw_sprite_clipped(*(u8 *)(iVar2 + 0x8F6 + iVar10 * 3), *(s16 *)(iVar2 + 0x90E) + iVar10 * 0x77 + 0x4E, 0x28, 0, D_00228887);
                }
            }
        } else {
            doShift = 1;
        }
        if (doShift) {
            uVar22 = *(u8 *)(iVar2 + 0x8F7);
            if (*(s8 *)(iVar2 + 0x910) == 0) {
                for (iVar10 = 0; iVar10 < 3; iVar10++) {
                    ui_draw_sprite_clipped(*(u8 *)(iVar2 + 0x8F6 + iVar10 * 3), iVar10 * 0x77 + 0x4E, 0x28, 0, D_00228887);
                }
                *(u8 *)(iVar2 + 0x90C) = 0;
            } else {
                iVar10 = (s32)uVar22 - 2;
                *(s16 *)(iVar2 + 0x90E) -= 0x77;
                uVar1 = *(u8 *)(iVar2 + 0x8FF);
                for (s32 k = 8; k >= 0; k--) *(u8 *)(iVar2 + 0x8F7 + k) = *(u8 *)(iVar2 + 0x8F4 + k);
                *(u8 *)(iVar2 + 0x8F6) = uVar1;
                if (iVar10 < 0) iVar10 += uVar15;
                else if (iVar10 >= (s32)uVar15) iVar10 -= uVar15;
                *(u8 *)(iVar2 + 0x8F4) = (u8)iVar10;
                *(u8 *)(iVar2 + 0x8F5) = 0;
                if (D_00228887 == 0) {
                    ui_load_timg_to_slot(*(s32 *)(GP32(0x1308) + *(u8 *)(iVar2 + 0x8F4) * 4), *(u8 *)(iVar2 + 0x8F6));
                } else {
                    ui_load_cimg_to_slot(*(u8 *)(iVar2 + 0x8F4), *(u8 *)(iVar2 + 0x8F6));
                }
                for (iVar10 = 0; iVar10 < 4; iVar10++) {
                    ui_draw_sprite_clipped(*(u8 *)(iVar2 + 0x8F6 + iVar10 * 3), *(s16 *)(iVar2 + 0x90E) + iVar10 * 0x77 + 0x4E, 0x28, 0, D_00228887);
                }
            }
        }
    }
    if (D_00228887 == 0) {
        iVar10 = *(s32 *)(GP32(0x1308) + uVar22 * 4);
        D_002288B3 = (u8)(iVar10 / 2);
        D_002288B4 = (u8)(iVar10 % 2);
        ui_text_select_font(3);
        ui_text_set_alpha(0.22f);
        uVar9 = ui_string_get((u32)D_002288B4 + (u32)D_002288B3 * 10 + 0x1389);
        ui_text_draw(5, 5, 5, uVar9, 0x104, 0x8D, 1);
        ui_text_set_alpha(1.0f);
        uVar9 = ui_string_get((u32)D_002288B4 + (u32)D_002288B3 * 10 + 0x1389);
        ui_text_draw(0xE6, 0xE6, 0xE6, uVar9, 0xFD, 0x86, 1);
        ui_draw_frame_border((iStack_c / 2) + 0x52, (iStack_8 / 2) + 0x52, (iStack_4 / 2) + 0x5C, 0xC5, 0x27, 0x138, 0x70, 1);
        frontend_draw_3d_icon(D_002288B3, D_002288B4, 0.0f, 0.0f);
        if (frontend_is_track_unlocked(D_002288B3, D_002288B4) == 0) {
            spawn_lock_particles(-0x4B80);
            particle_sys_render(NULL);
            *(s32 *)(GP32(0x33A0) + 0x1E00) = 0;
            prim_set_viewport_from_cam(*(s32 *)(iVar2 + 0xD8));
            uVar9 = ui_string_get(0xFAB);
            ui_draw_button_box(1, uVar9, 0x58, 0x15E);
            frontend_render_3d_preview(88.0f, 344.0f, 3.38f, (f32)((u32)*(s32 *)(iVar2 + 0xE0) % 0x168u) * 0.017453292f, 0.0f, 0.0f, 0, 0);
        } else {
            fVar33 = (f32)*(s32 *)(iVar2 + 200) / 10000.0f;
            if (D_0022871B != 6 && D_0022871B != 14) {
                if (D_00228888 == 0) {
                    iVar6 = (u32)D_002288B3 * 11 * 0x20 + (u32)D_002288B4 * 11 * 0x10;
                    if (*(s32 *)(&D_002288BC[iVar6 + 12]) != 0) {
                        uVar9 = ui_string_get(0xA37);
                        ui_draw_record_card(fVar33, 0x20, 0x123, 0x6D, 0x4B, uVar9, &D_002288BC[iVar6], (void *)0, *(s32 *)(&D_002288BC[iVar6 + 12]));
                    }
                } else {
                    iVar6 = (u32)D_002288B4 * 200 + (u32)D_002288B3 * 400;
                    if (*(s32 *)(&D_002293BC[iVar6 + 12]) > 0) {
                        uVar9 = ui_string_get(0xA37);
                        ui_draw_record_card(fVar33, 0x20, 0x123, 0x6D, 0x4B, uVar9, &D_002293BC[iVar6], D_001E8C50, *(s32 *)(&D_002293BC[iVar6 + 12]));
                    }
                }
            }
        }
        D_002288B3 = (u8)((s32)uVar22 >> 1);
        D_002288B4 = (u8)uVar22 & 1;
        bVar3 = D_002288B3;
        bVar4 = D_002288B4;
        if (D_00228888 != 0) {
            bVar3 = D_002288B5;
            bVar4 = D_002288B6;
            D_002288B7 = D_002288B3;
            D_002288B8 = D_002288B4;
        }
    } else {
        D_002288B2 = (u8)uVar22;
        ui_text_select_font(3);
        ui_text_set_shadow(3.0f, 0.5f);
        uVar9 = ui_string_get(D_002288B2 + 0x13D8);
        ui_text_draw(0xE6, 0xE6, 0xE6, uVar9, 0xFD, 0x90, 1);
        ui_text_set_shadow(0.0f, 0.0f);
        ui_draw_frame_border((iStack_c / 2) + 0x52, (iStack_8 / 2) + 0x52, (iStack_4 / 2) + 0x5C, 0xC5, 0x27, 0x138, 0x78, 1);
        iVar10 = GP32(0xBC8) * 8;
        *(s32 *)(iVar2 + 0x8E8) = iVar10 % 88000 - 13000;
        fVar33 = -5.681818e-06f * (f32)(*(s32 *)(iVar2 + 0x8E8) - 88000);   /* f13, 0xB6BEA672 */
        frontend_draw_3d_icon(*(u32 *)(&GP8(-0x5CC0) + (u32)D_002288B2 * 0x20),
                      *(s32 *)(&GP8(-0x5CBC) + (u32)D_002288B2 * 0x20) - 1, 0.2f - fVar33, fVar33);
        *(s32 *)(iVar2 + 0x8E8) = (iVar10 + 0x7295) % 88000 - 13000;
        fVar33 = -5.681818e-06f * (f32)(*(s32 *)(iVar2 + 0x8E8) - 88000);   /* f13, 0xB6BEA672 */
        frontend_draw_3d_icon(*(u32 *)(&GP8(-0x5CC8) + (u32)D_002288B2 * 0x20),
                      *(s32 *)(&GP8(-0x5CC4) + (u32)D_002288B2 * 0x20) - 1, 0.2f - fVar33, fVar33);
        *(s32 *)(iVar2 + 0x8E8) = (iVar10 + 0xE52A) % 88000 - 13000;
        fVar33 = -5.681818e-06f * (f32)(*(s32 *)(iVar2 + 0x8E8) - 88000);   /* f13, 0xB6BEA672 */
        frontend_draw_3d_icon(*(u32 *)(&GP8(-0x5CD0) + (u32)D_002288B2 * 0x20),
                      *(s32 *)(&GP8(-0x5CCC) + (u32)D_002288B2 * 0x20) - 1, 0.2f - fVar33, fVar33);
        ui_text_select_font(1);
        ui_text_set_shadow(2.0f, 0.75f);
        iVar10 = 0;
        if (*(s32 *)(iVar2 + 0x8E8) > -10001 && *(s32 *)(iVar2 + 0x8E8) < 0x4B85) {
            iVar10 = 100;
            ui_text_set_outline(1.8f);
        }
        if (*(s32 *)(&GP8(-0x5CD0) + (u32)D_002288B2 * 0x20) == 1 &&
            *(s32 *)(&GP8(-0x5CCC) + (u32)D_002288B2 * 0x20) == 1) {
            text_set_scale_xy(0.9f, GPF32(-0x5D40));
        }
        uVar9 = ui_string_get(*(s32 *)(&GP8(-0x5CCC) + (u32)D_002288B2 * 0x20) +
                              *(s32 *)(&GP8(-0x5CD0) + (u32)D_002288B2 * 0x20) * 10 + 5000);
        ui_text_draw((iStack_c / 2) + 0x7F, (iStack_8 / 2) + 0x7F, iVar10 + 0x3C, uVar9, 0x21, 0x8B, 0);
        text_set_scale_xy(1.0f, GPF32(-0x5D40));
        ui_text_set_outline(0.0f);
        iVar10 = 0;
        if (*(s32 *)(iVar2 + 0x8E8) > 0x4B84 && *(s32 *)(iVar2 + 0x8E8) < 0xBE1A) {
            iVar10 = 100;
            ui_text_set_outline(1.8f);
        }
        uVar9 = ui_string_get(*(s32 *)(&GP8(-0x5CC4) + (u32)D_002288B2 * 0x20) +
                              *(s32 *)(&GP8(-0x5CC8) + (u32)D_002288B2 * 0x20) * 10 + 5000);
        ui_text_draw((iStack_c / 2) + 0x7F, (iStack_8 / 2) + 0x7F, iVar10 + 0x3C, uVar9, 0x21, 0xBB, 0);
        ui_text_set_outline(0.0f);
        iVar10 = *(s32 *)(iVar2 + 0x8E8);
        iVar6 = 0;
        if (iVar10 < -10000 || (iVar10 > 0xBE19 && iVar10 < 77999)) {
            iVar6 = 100;
            ui_text_set_outline(1.8f);
        }
        uVar9 = ui_string_get(*(s32 *)(&GP8(-0x5CBC) + (u32)D_002288B2 * 0x20) +
                              *(s32 *)(&GP8(-0x5CC0) + (u32)D_002288B2 * 0x20) * 10 + 5000);
        ui_text_draw((iStack_c / 2) + 0x7F, (iStack_8 / 2) + 0x7F, iVar6 + 0x3C, uVar9, 0x21, 0xEB, 0);
        ui_text_set_outline(0.0f);
        ui_text_set_shadow(0.0f, 0.0f);
        if (frontend_is_track_unlocked(D_002288B2, D_002288B4) == 0) {
            spawn_lock_particles(-0x4BB0);
            particle_sys_render(NULL);
            *(s32 *)(GP32(0x33A0) + 0x1E00) = 0;
            prim_set_viewport_from_cam(*(s32 *)(iVar2 + 0xD8));
            uVar9 = ui_string_get(0xFAB);
            ui_draw_button_box(1, uVar9, 0x58, 0x15E);
            frontend_render_3d_preview(88.0f, 344.0f, 3.3124f, (f32)((u32)*(s32 *)(iVar2 + 0xE0) % 0x168u) * 0.017453292f, 0.0f, 0.0f, 0, 0);
            bVar3 = D_002288B5;
            bVar4 = D_002288B6;
        } else {
            fVar33 = (f32)*(s32 *)(iVar2 + 200) / 10000.0f;
            bVar3 = D_002288B5;
            bVar4 = D_002288B6;
            if (D_00228886 == 0) {
                iVar10 = (u32)D_002288B2 * 100;
                if (*(s32 *)(&D_0022A04C[iVar10 + 4]) != 0) {
                    uVar9 = ui_string_get(0xA35);
                    ui_draw_record_card(fVar33, 0x1F, 0x122, 0x6E, 0x4B, uVar9, &D_0022A04C[iVar10 + 8], (void *)0, -(s32)*(s8 *)(&D_0022A04C[iVar10]));
                }
            } else {
                iVar10 = (u32)D_002288B2 * 0x8C;
                if (*(s32 *)(&D_0022A560[iVar10 + 4]) != 0) {
                    uVar9 = ui_string_get(0xA35);
                    ui_draw_record_card(fVar33, 0x1F, 0x118, 0x6E, 0x58, uVar9, &D_0022A560[iVar10 + 8], &D_0022A560[iVar10 + 0x11], -(s32)*(s8 *)(&D_0022A560[iVar10]));
                }
            }
        }
    }
    D_002288B6 = bVar4;
    D_002288B5 = bVar3;
    lVar8 = ui_pad_button_hit(0x2000, uVar21, 0);
    if (lVar8 == 0) {
        lVar8 = ui_pad_button_hit(0x8000, uVar21, 0);
        if (lVar8 == 0) {
            lVar8 = ui_pad_button_hit(0x80, uVar21, 1);
            if (lVar8 == 0) {
                lVar8 = ui_pad_button_hit(0x40, uVar21, 1);
                if (lVar8 == 0) {
                    if (ui_pad_button_hit(0x10, uVar21, 1) != 0) {
                        GP16(0x1306) = (s16)D_002288B0;
                        *(s16 *)(iVar2 + 4) = 0x4B0;
                    }
                } else {
                    iVar10 = *(s32 *)(GP32(0x1308) + uVar22 * 4);
                    uVar15 = (D_00228887 == 0) ? (u32)(iVar10 / 2) : (u32)D_002288B2;
                    uVar11 = (u32)(iVar10 % 2);
                    if (frontend_is_track_unlocked(uVar15, uVar11) == 0 || *(s8 *)(iVar2 + 0x90C) != 0) {
                        if (*(s8 *)(iVar2 + 0x90C) == 0) {
                            audio_play_ui_sfx(0x4C, -1);
                        }
                    } else if (D_00228887 == 0) {
                        audio_play_ui_sfx(0x48, -1);
                        *(s16 *)(iVar2 + 4) = 0;
                        *(u8 *)(iVar2 + 0x918) = 1;
                        D_002288B0 = (u8)(iVar10 / 2);
                        D_002288B1 = (s8)(iVar10 % 2);
                    } else {
                        D_002288B0 = D_002288B2;
                        D_002288B1 = 0;
                        *(s16 *)(iVar2 + 4) = 0x44C;
                    }
                }
            } else if (*(s8 *)(iVar2 + 0x90C) == 0) {
                if (D_00228887 == 0) {
                    D_00228719 = 0xFF;
                    D_0022870E = 0xFF;
                    GP16(0x1306) = (s16)uVar22;
                    iVar10 = *(s32 *)(GP32(0x1308) + uVar22 * 4);
                    D_002288B0 = (u8)(iVar10 / 2);
                    D_002288B1 = (s8)(iVar10 % 2);
                    *(s16 *)(iVar2 + 4) = 0x578;
                } else {
                    D_002288B0 = D_0022A048;
                    D_002288B1 = D_0022A049;
                    D_0022A048 = D_002288B2;
                    D_0022A049 = (D_00228886 != 0);
                    *(s16 *)(iVar2 + 4) = 0x640;
                }
            }
        } else {
            if (*(s8 *)(iVar2 + 0x90C) == 0) {
                *(u8 *)(iVar2 + 0x90C) = 1;
                *(s16 *)(iVar2 + 0x90E) = -0x77;
                uVar1 = *(u8 *)(iVar2 + 0x8FF);
                iVar10 = (s32)uVar22 - 2;
                for (s32 k = 8; k >= 0; k--) *(u8 *)(iVar2 + 0x8F7 + k) = *(u8 *)(iVar2 + 0x8F4 + k);
                *(u8 *)(iVar2 + 0x8F6) = uVar1;
                if (iVar10 < 0) iVar10 += uVar15;
                else if (iVar10 >= (s32)uVar15) iVar10 -= uVar15;
                *(u8 *)(iVar2 + 0x8F4) = (u8)iVar10;
                *(u8 *)(iVar2 + 0x8F5) = 0;
                *(u8 *)(iVar2 + 0x8E4) = 0xFF;
                *(u8 *)(iVar2 + 0xC) = 1;
                if (D_00228887 != 0) {
                    ui_load_cimg_to_slot(*(u8 *)(iVar2 + 0x8F4), *(u8 *)(iVar2 + 0x8F6));
                } else {
                    ui_load_timg_to_slot(*(s32 *)(GP32(0x1308) + *(u8 *)(iVar2 + 0x8F4) * 4), *(u8 *)(iVar2 + 0x8F6));
                }
            }
            *(u8 *)(iVar2 + 0x910) = 0;
        }
    } else {
        if (*(s8 *)(iVar2 + 0x90C) == 0) {
            *(u8 *)(iVar2 + 0x90C) = 0xFF;
            uVar22 += 2;
            *(s16 *)(iVar2 + 0x90E) = 0;
            if ((s32)uVar22 < 0) uVar22 += uVar15;
            else if (uVar22 >= uVar15) uVar22 -= uVar15;
            *(u8 *)(iVar2 + 0x8FD) = (u8)uVar22;
            *(u8 *)(iVar2 + 0x8FE) = 0;
            *(u8 *)(iVar2 + 0x8E4) = 0xFF;
            *(u8 *)(iVar2 + 0xC) = 1;
            if (D_00228887 != 0) {
                ui_load_cimg_to_slot(*(u8 *)(iVar2 + 0x8FD), *(u8 *)(iVar2 + 0x8FF));
            } else {
                ui_load_timg_to_slot(*(s32 *)(GP32(0x1308) + *(u8 *)(iVar2 + 0x8FD) * 4), *(u8 *)(iVar2 + 0x8FF));
            }
        }
        *(u8 *)(iVar2 + 0x910) = 0;
    }
    ui_pad_update_repeat();
    if (*(s8 *)(iVar2 + 0x90C) < 1) {
        if (*(s8 *)(iVar2 + 0x90C) < 0) {
            *(s32 *)(iVar2 + 200) = -3000;
            *(s8 *)(iVar2 + 0x90C) = (s8)(s32)((f32)GP32(0xBC4) * -0.3f);
        }
    } else {
        *(s32 *)(iVar2 + 200) = -3000;
        *(s8 *)(iVar2 + 0x90C) = (s8)(s32)((f32)GP32(0xBC4) * 0.3f);
    }
    iVar10 = *(s32 *)(iVar2 + 200) + 0x78;
    if (iVar10 < -10000) iVar10 = -10000;
    else if (iVar10 > 10000) iVar10 = 10000;
    *(s32 *)(iVar2 + 200) = iVar10;
    *(s32 *)(iVar2 + 0xE0) += (s32)((f32)GP32(0xBC4) * 0.07f);
    if (*(s8 *)(iVar2 + 7) != 0) {
        if (*(s8 *)(iVar2 + 0x918) == 0) {
            if (*(s16 *)(iVar2 + 4) == 0x44C) {
                D_0022888A = 0;
                D_002288B1 = 0;
                D_00228887 = 1;
                for (iVar10 = 0; iVar10 < (s32)D_0022871A; iVar10++) {
                    *(u8 *)(iVar2 + 0x919 + iVar10) = 1;
                }
            }
        } else {
            frontend_build_race_roster(0);
            *(s16 *)(GP32(0x120C) + 4) = 0x7B6;
        }
    }
}
