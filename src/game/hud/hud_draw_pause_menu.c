/* @orig func_001B17A0 0x001B17A0 */
#include "ps2types.h"

extern s8 text_get_immediate_mode(void);
extern void text_set_immediate_mode(s8);
extern void text_set_font(s32);
extern void text_set_advance_scale(f32 value);
extern void hud_draw_button_prompts(f32 param_1, s32 param_2);
extern void gfx_draw_quad_solid(f32, f32, f32, f32, void *);
extern void hud_draw_dialog_frame(f32, f32, f32, f32);
extern void sprintf(char *, void *, ...);
extern void text_set_flags(s32);
extern u8 fptoui(f32);
extern void text_set_scale_xy(f32 param1, f32 param2);
extern void text_draw(f32, f32, const char *);
extern void strcat(char *, const void *);
extern s32 strlen(const char *);
extern void strcpy(char *, const void *);
extern void audio_mute_save_volumes(void);
extern void stream_request_music_restart(void);
extern void race_sync_car_timers(void);
extern void hud_pause_get_menu_layout(s32, void *, s32 *, s32 *);

extern s8 D_00228886;
extern s8 D_00228887;
extern u8 D_001ED050[];
extern u8 D_001ED060[];
extern u8 D_001E93A8[];
extern u8 D_00228724[];
extern u8 D_001E93D0[];
extern u8 D_001E93D8[];
extern u8 D_001E93E0[];
extern u8 D_001E9388[];
extern u8 D_001E93E8[];
extern u8 D_001E93F8[];
extern u8 D_001E9410[];
extern u8 D_001E9370[];
extern u8 D_001E9380[];
extern u8 D_00228704[];
extern void *D_001EAC80[];
extern f32 D_001EB120[];
extern u8 D_00228640[];

static void set_color(f32 r, f32 g, f32 b, f32 a) {
    s32 base = GP32(-0x7C40);
    *(u8 *)(base + 0xDC) = 0x12;
    *(u8 *)(base + 0x94) = fptoui(r * 255.0f);
    *(u8 *)(base + 0x95) = fptoui(g * 255.0f);
    *(u8 *)(base + 0x96) = fptoui(b * 255.0f);
    *(u8 *)(base + 0x97) = fptoui(a * 255.0f);
}

void hud_draw_pause_menu(void) {
    const char *puVar1;
    s32 bVar2;
    s32 iVar4;
    s8 cVar5;
    s32 iVar6;
    s32 *piVar7;
    s32 iVar8;
    s32 iVar9;
    s32 *piVar10;
    const char *pcVar12;
    s32 iVar13;
    u32 uVar14;
    s32 iVar15;
    s32 iVar16;
    s32 iVar17;
    f32 fVar21, fVar22, fVar23, fVar24, fVar25;
    s32 iStack_100;
    char acStack_d1[65];
    u8 auStack_90[32];
    s32 aiStack_70[20];
    s32 iStack_8;
    s32 iStack_4;

    iStack_100 = GP32(0xB80) * 0x12 + 0x54;
    iVar9 = GP32(0xB80) >> 1;
    if (D_00228886 != 0) {
        iStack_100 += iVar9 * 0x12;
        for (iVar6 = 0; iVar6 < iVar9; iVar6++) {
            aiStack_70[iVar6 * 5 + 0] = iVar6;
            aiStack_70[iVar6 * 5 + 1] = -1;
            aiStack_70[iVar6 * 5 + 2] = -1;
            aiStack_70[iVar6 * 5 + 3] = 0;
            aiStack_70[iVar6 * 5 + 4] = 0;
        }
    }
    iVar6 = iStack_100 + 0x30;
    if (iVar6 < 0) iVar6 = iStack_100 + 0x31;
    iVar6 = -(iVar6 >> 1);
    acStack_d1[0] = text_get_immediate_mode();
    text_set_immediate_mode(1);
    text_set_font(3);
    text_set_advance_scale(1.0f);
    fVar21 = (f32)(iStack_100 + 6);
    if ((s8)GP8(0xAC2) == 0) {
        hud_draw_button_prompts((f32)(iVar6 + 0xFF) + fVar21 + 14.0f, 0);
    }
    s32 *pAD0 = (s32 *)GP32(0xAD0);
    iVar8 = (pAD0[10] == 1) ? 0x13C : 0x15E;
    iVar4 = -(iVar8 >> 1);
    iVar13 = iVar4 + 0x100;
    fVar24 = (f32)(iVar4 + 0xFB) * 0.0019569471f;
    iVar15 = 0x206 - (iVar13 * 2 - 3);
    gfx_draw_quad_solid(fVar24, (f32)(iVar6 + 0xD1) * 0.0022371365f, (f32)iVar15 * 0.0019569471f, 0x1.a583260000000p-4f /* 0x3DD2C193 (orig; decimal 0.10290823 rounds elsewhere) */, D_001ED050);
    fVar23 = (f32)(iVar6 + 0xFF) * 0.0022371365f;
    fVar25 = (f32)(iStack_100 + 9) * 0.0022371365f;
    gfx_draw_quad_solid(fVar24, fVar23, 0.0058708414f, fVar25, D_001ED050);
    gfx_draw_quad_solid((f32)(0x200 - (iVar4 + 0xFF)) * 0.0019569471f, fVar23, 0.0058708414f, fVar25, D_001ED050);
    fVar23 = (f32)(iVar4 + 0xFE) * 0.0019569471f;
    fVar24 = (f32)(0x200 - (iVar13 * 2 - 4)) * 0.0019569471f;
    gfx_draw_quad_solid(fVar23, (f32)(iVar6 + 0x105 + iStack_100) * 0.0022371365f, fVar24, 0x1.b7d6c40000000p-8f /* 0x3BDBEB62 (orig; decimal 0.006711409 rounds elsewhere) */, D_001ED050);
    gfx_draw_quad_solid(fVar23, (f32)(iVar6 + 0xFF) * 0.0022371365f, fVar24, fVar21 * 0.0022371365f, D_001ED060);
    hud_draw_dialog_frame((f32)(iVar4 + 0xFD), (f32)(iVar6 + 0xD3), (f32)iVar15, (f32)(iStack_100 + 0x37));
    sprintf(acStack_d1 + 1, D_001E93A8, (void *)GP32(-0x4880), D_00228724);
    text_set_font(3);
    *(u8 *)(GP32(-0x7C40) + 0xF0) = 0;
    *(u32 *)(GP32(-0x7C40) + 0xF8) = 0x3BC49BA6;
    *(u32 *)(GP32(-0x7C40) + 0xFC) = 0x3BE56042;
    text_set_flags(0x10002);
    set_color(GPF32(-0x46D0), GPF32(-0x46CC), GPF32(-0x46C8), GPF32(-0x46C4));
    text_set_scale_xy(1.2f, 1.2f);
    text_draw(0.5f, (f32)(iVar6 + 0xD6) * 0.0022371365f, acStack_d1 + 1);
    text_set_scale_xy(1.0f, 1.0f);
    pcVar12 = (const char *)GP32(-0x487C);
    if (pAD0[10] != 1) {
        acStack_d1[1] = '\0';
        strcat(acStack_d1 + 1, (void *)GP32(-0x4878));
        if (pAD0[0] == 1) {
            strcat(acStack_d1 + 1, (void *)GP32(-0x4870));
        } else if (pAD0[0] == 0) {
            strcat(acStack_d1 + 1, (void *)GP32(-0x4874));
        } else {
            strcat(acStack_d1 + 1, (void *)GP32(-0x486C));
        }
        strcat(acStack_d1 + 1, (void *)GP32(-0x4868));
        if (pAD0[9] == 0) {
            strcat(acStack_d1 + 1, (void *)GP32(-0x482C));
        } else {
            strcat(acStack_d1 + 1, (void *)GP32(-0x4864));
        }
        pcVar12 = acStack_d1 + 1;
    }
    set_color(GPF32(-0x46C0), GPF32(-0x46BC), GPF32(-0x46B8), GPF32(-0x46B4));
    text_set_flags(2);
    text_draw(0.5f, (f32)(iVar6 + 0xEC) * 0.0022371365f, pcVar12);
    text_set_flags(2);
    puVar1 = (const char *)((pAD0[10] == 1) ? GP32(-0x485C) : GP32(-0x4858));
    fVar21 = (f32)(iVar6 + 0x101) * 0.0022371365f;
    text_draw((f32)(iVar13 + iVar8 - 0x88) * 0.0019569471f, fVar21, puVar1);
    puVar1 = (const char *)((pAD0[10] == 1) ? GP32(-0x4854) : GP32(-0x4850));
    text_draw((f32)(iVar13 + iVar8 - 0x30) * 0.0019569471f, fVar21, puVar1);
    bVar2 = 1;
    set_color(GPF32(-0x4740), GPF32(-0x473C), GPF32(-0x4738), GPF32(-0x4734));
    iVar15 = iVar6 + 0x113;
    piVar10 = (s32 *)(&GP8(0xB90));
    iVar16 = iVar13 + iVar8 - 0x88;
    iVar13 = iVar13 + iVar8 - 0x30;
    fVar21 = (f32)(iVar4 + 0x10C) * 0.0019569471f;
    fVar25 = (f32)(iVar4 + 0x11E) * 0.0019569471f;
    for (iVar8 = 0; iVar8 < GP32(0xB80); iVar8++) {
        text_set_flags(0);
        sprintf(acStack_d1 + 1, D_001E93D0, iVar8 + 1);
        fVar22 = (f32)iVar15 * 0.0022371365f;
        text_draw(fVar21, fVar22, acStack_d1 + 1);
        if (D_00228886 != 0 && *(s32 *)(*piVar10 + 0x10C) != 0) {
            uVar14 = *(u8 *)(*piVar10 + 200);
            if (aiStack_70[uVar14 * 5 + 1] < 0) {
                aiStack_70[uVar14 * 5 + 1] = iVar8;
            } else {
                aiStack_70[uVar14 * 5 + 2] = iVar8;
            }
            aiStack_70[uVar14 * 5 + 4] += *(s32 *)(*piVar10 + 0x10C);
        }
        iVar4 = *piVar10;
        if (*(s8 *)(iVar4 + 0xC6) == 1) {
            cVar5 = (s8)(&GP8(0xA81))[*(u8 *)(iVar4 + 0x137) * 8];
            sprintf(acStack_d1 + 1, D_001E93D8, D_00228704 + cVar5 * 11);
        } else {
            sprintf(acStack_d1 + 1, D_001E93D8,
                          D_001EAC80[(u32)(&GP8(0xA82))[*(u8 *)(iVar4 + 0x137) * 8] * 7]);
        }
        if (pAD0[10] == 0) {
            iVar4 = strlen(acStack_d1 + 1);
            sprintf(acStack_d1 + iVar4 + 1, D_001E93E0, *(u8 *)(*piVar10 + 0x137) + 1);
        }
        if (D_00228886 == 0) {
            if (*(s8 *)(*piVar10 + 0xC6) == 1) {
                set_color(GPF32(-0x4730), GPF32(-0x472C), GPF32(-0x4728), GPF32(-0x4724));
            } else {
                set_color(GPF32(-0x4740), GPF32(-0x473C), GPF32(-0x4738), GPF32(-0x4734));
            }
        } else {
            iVar17 = *(u8 *)(*piVar10 + 200) * 4;
            set_color(D_001EB120[iVar17], D_001EB120[iVar17 + 1], D_001EB120[iVar17 + 2], D_001EB120[iVar17 + 3]);
        }
        text_draw(fVar25, fVar22, acStack_d1 + 1);
        set_color(GPF32(-0x4740), GPF32(-0x473C), GPF32(-0x4738), GPF32(-0x4734));
        iVar4 = *(s32 *)(*piVar10 + 0x10C);
        iVar17 = *(u8 *)(*piVar10 + 0x137) * 0x18;
        if (iVar4 != 0 && D_00228640[iVar17 + 4] == 0) {
            *(s32 *)(&D_00228640[iVar17 + 8]) = (iVar4 + 1) / 0xC;
            D_00228640[iVar17 + 4] = (u8)(iVar8 + 1);
        }
        text_set_flags(2);
        if (pAD0[10] == 1) {
            u32 idx = **(u8 **)(*piVar10 + 0x158);
            sprintf(acStack_d1 + 1, D_001E9388, *(u32 *)(&GP8(0xC2C) + (idx * 0x18 - idx) * 4));
        } else if (*(s32 *)(*piVar10 + 0x10C) == 0) {
            strcpy(acStack_d1 + 1, (void *)GP32(-0x484C));
            bVar2 = 0;
        } else {
            uVar14 = *(u32 *)(&D_00228640[iVar17 + 8]);
            sprintf(acStack_d1 + 1, D_001E93E8, uVar14 / 6000, (uVar14 / 100) % 60, (s32)uVar14 % 100);
        }
        text_draw((f32)iVar16 * 0.0019569471f, fVar22, acStack_d1 + 1);
        iVar4 = iVar13;
        if (pAD0[10] == 1) {
            if (*(s32 *)(*piVar10 + 0x10C) == 0) {
                strcpy(acStack_d1 + 1, (void *)GP32(-0x484C));
                bVar2 = 0;
            } else {
                u32 t = *(u32 *)(&D_00228640[iVar17 + 8]);
                sprintf(acStack_d1 + 1, D_001E93F8, t / 6000, ((t + 49) / 100) % 60);
            }
        } else {
            iVar17 = *(s32 *)(*piVar10 + 0x110);
            if (iVar17 < 1) {
                acStack_d1[1] = '\0';
                iVar4 = iVar16;
            } else {
                sprintf(acStack_d1 + 1, D_001E9410, iVar17 / 72000, (iVar17 / 1200) % 60, (iVar17 / 12) % 100);
            }
        }
        if (acStack_d1[1] != '\0') {
            text_draw((f32)iVar4 * 0.0019569471f, fVar22, acStack_d1 + 1);
        }
        iVar15 += 0x12;
        piVar10 += 1;
    }
    if (bVar2 && (s8)GP8(0xA55) < 0) {
        if (GP32(0xA44) < 0) GP32(0xA44) = 0;
        if (GP32(0xA44) < 72000) GP32(0xA44) += GP32(0xBC4);
        if (GP32(0xA44) >= 72000) {
            audio_mute_save_volumes();
            stream_request_music_restart();
            GP8(0xA55) = 0;
        }
    }
    if ((s8)GP8(0xAC1) != 0 && (s8)GP8(0xA55) < 0) {
        audio_mute_save_volumes();
        stream_request_music_restart();
        GP8(0xA55) = 0;
        race_sync_car_timers();
    }
    if (D_00228886 != 0) {
        for (iVar8 = 0; iVar8 < iVar9; iVar8++) {
            piVar10 = &aiStack_70[iVar8 * 5];
            for (iVar4 = 0; iVar4 < 2; iVar4++) {
                switch (piVar10[1 + iVar4]) {
                case 0: piVar10[3] += 10; break;
                case 1: piVar10[3] += 8; break;
                case 2: piVar10[3] += 6; break;
                case 3: piVar10[3] += 4; break;
                case 4: piVar10[3] += 3; break;
                case 5: piVar10[3] += 2; break;
                case 6: piVar10[3] += 1; break;
                }
            }
        }
        for (iVar8 = 0; iVar8 < iVar9; iVar8++) {
            piVar10 = &aiStack_70[iVar8 * 5];
            for (iVar4 = iVar8 + 1; iVar4 < iVar9; iVar4++) {
                piVar7 = &aiStack_70[iVar4 * 5];
                if (piVar10[3] < piVar7[3] || (piVar7[3] == piVar10[3] && piVar7[4] < piVar10[4])) {
                    for (s32 k = 0; k < 5; k++) {
                        s32 tmp = piVar10[k];
                        piVar10[k] = piVar7[k];
                        piVar7[k] = tmp;
                    }
                }
            }
        }
        set_color(GPF32(-0x4740), GPF32(-0x473C), GPF32(-0x4738), GPF32(-0x4734));
        for (iVar8 = 0; iVar8 < iVar9; iVar8++) {
            piVar10 = &aiStack_70[iVar8 * 5];
            f32 yPos = (f32)(iVar6 + 0x11B + GP32(0xB80) * 0x12 + iVar8 * 0x12) * 0.0022371365f;
            text_set_flags(0);
            sprintf(acStack_d1 + 1, D_001E93D0, iVar8 + 1);
            text_draw(fVar21, yPos, acStack_d1 + 1);
            sprintf(acStack_d1 + 1, D_001E9370, (void *)GP32(-0x4848), piVar10[0] + 1);
            iVar13 = piVar10[0] * 4;
            set_color(D_001EB120[iVar13], D_001EB120[iVar13 + 1], D_001EB120[iVar13 + 2], D_001EB120[iVar13 + 3]);
            text_draw(fVar25, yPos, acStack_d1 + 1);
            text_set_flags(2);
            set_color(GPF32(-0x4740), GPF32(-0x473C), GPF32(-0x4738), GPF32(-0x4734));
            if (piVar10[1] < 0 || piVar10[2] < 0) {
                strcpy(acStack_d1 + 1, (void *)GP32(-0x484C));
            } else {
                sprintf(acStack_d1 + 1, D_001E9380, piVar10[3], (void *)GP32(-0x48C0));
                if (piVar10[3] == 1) {
                    iVar15 = strlen(acStack_d1 + 1);
                    acStack_d1[iVar15] = '\0';
                }
            }
            text_draw((f32)iVar16 * 0.0019569471f, yPos, acStack_d1 + 1);
        }
    }
    if (D_00228887 != 0 && GP8(0xA41) == 0) {
        GP8(0xA41) = 1;
    }
    text_set_flags(0);
    iStack_100 = iVar6 + 0x103 + iStack_100;
    for (uVar14 = 0, iVar9 = 0; (s32)uVar14 < 3; uVar14++, iVar9 += 0x12) {
        if (uVar14 != 0 || D_00228887 == 0) {
            if (uVar14 == 2) {
                strcpy(acStack_d1 + 1, (void *)((D_00228887 == 0) ? GP32(-0x4838) : GP32(-0x483C)));
            } else if (uVar14 == 1) {
                strcpy(acStack_d1 + 1, (void *)GP32(-0x4840));
            } else {
                strcpy(acStack_d1 + 1, (void *)GP32(-0x4844));
            }
            iVar6 = (D_00228887 == 0) ? 0 : 0xC;
            bVar2 = 1;
            if (uVar14 == GP8(0xA41)) {
                if ((s8)GP8(0xA40) != 0) {
                    hud_pause_get_menu_layout((s8)GP8(0xA40) == 2, auStack_90, &iStack_8, &iStack_4);
                    strcat(acStack_d1 + 1, auStack_90);
                    iVar8 = strlen(acStack_d1 + 1);
                    acStack_d1[(iVar8 - iStack_8) + 1] = 1;
                    cVar5 = ((GP32(0xBD0) & 0x100) == 0) ? 2 : 13;
                    iVar8 = strlen(acStack_d1 + 1);
                    acStack_d1[(iVar8 - iStack_8) + 2] = cVar5;
                    iVar8 = strlen(acStack_d1 + 1);
                    bVar2 = 0;
                    acStack_d1[(iVar8 - iStack_4) + 1] = 2;
                }
                gfx_draw_quad_solid(fVar23, (f32)(((iStack_100 - 0x37) - iVar6) + iVar9) * 0.0022371365f, fVar24, 0.04474273f, D_001ED050);
                if (bVar2) {
                    set_color(GPF32(-0x4760), GPF32(-0x475C), GPF32(-0x4758), GPF32(-0x4754));
                } else {
                    set_color(GPF32(-0x4750), GPF32(-0x474C), GPF32(-0x4748), GPF32(-0x4744));
                }
            } else {
                set_color(GPF32(-0x4740), GPF32(-0x473C), GPF32(-0x4738), GPF32(-0x4734));
            }
            text_draw(fVar21, (f32)(((iStack_100 - 0x36) - iVar6) + iVar9) * 0.0022371365f, acStack_d1 + 1);
        }
    }
    text_set_immediate_mode(acStack_d1[0]);
}
