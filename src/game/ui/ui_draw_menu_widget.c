/* @orig func_0019BE70 0x0019BE70 */
#include "ps2types.h"

extern void ui_draw_rect(s32, s32, s32, s32, s32, s32, s32, s32);
extern void ui_draw_line(s32 r, s32 g, s32 b, s32 x0, s32 y0, s32 x1, s32 y1, s32 thickness, s32 alpha_mode);
extern void particle_sys_render(void *view);
extern void ui_draw_sprite_quad(f32 f12, f32 f13, f32 f14, f32 f15, f32 f16, s32 s0);
extern void ui_text_select_font(s32);
extern s32 strcasecmp(const char *, void *);
extern void text_set_advance_scale(f32 value);
extern void text_set_scale_xy(f32 param1, f32 param2);
extern u32 strlen(const char *);
extern s32 text_get_width_px(const char *);
extern s32 ui_text_draw(s32 r, s32 g, s32 b, u32 param_4, s32 posX, s32 posY, s32 alignMode);

extern u8 D_001E8CD0[];
extern u8 D_001E8CF0[];
extern u8 D_001E8D10[];

void ui_draw_menu_widget(s32 param_1, s32 param_2, s32 param_3, s32 param_4, const char *param_5) {
    char uVar1;
    s32 iVar2;
    s32 iVar3;
    s32 iVar4;
    u32 uVar5;
    s32 lVar6;
    f32 *pfVar7;
    s32 iVar8;
    s32 iVar9;
    s32 iVar10;
    u32 uVar11;
    s32 uVar12;
    s32 uVar13;
    f32 fVar14, fVar15, fVar16, fVar17, fVar18, fVar19, fVar20, fVar21, fVar22, fVar23;
    char auStack_51[33];
    f32 fStack_30, fStack_2c, fStack_20, fStack_1c, fStack_18, fStack_14, fStack_10, fStack_c, fStack_4;

    iVar3 = GP32(0x120C);
    iVar9 = *(s16 *)(param_4 + 4) + 9 + (s32)*(s8 *)(param_4 + 0x1C);
    iVar10 = (s32)*(s16 *)(param_4 + 6);
    iVar4 = (s32)((u32)*(u8 *)(param_4 + 0x19) * (s32)*(s16 *)(param_4 + 0x1A)) / 10000;
    if (param_1 == 0x15 && param_2 == 0x15 && param_3 == 0) {
        uVar12 = 0xE6;
        uVar13 = 0xE6;
    } else {
        uVar12 = 0xE0;
        uVar13 = 10;
    }
    if (iVar4 != 0) {
        ui_draw_rect(0x35, 0x36, 0x6E, (iVar9 + 0xA2) - *(s16 *)(iVar3 + 10), iVar10,
                      (iVar9 + 0xA1 + iVar4) - *(s16 *)(iVar3 + 10), iVar10 + 0x1A, -0xB5);
        ui_draw_line(200, 200, 100, (iVar9 + 0xA2) - *(s16 *)(iVar3 + 10), iVar10,
                      (iVar9 + 0x9E + iVar4) - *(s16 *)(iVar3 + 10), iVar10, 1, -0xC9);
        ui_draw_line(200, 200, 100, (iVar9 + 0xA2) - *(s16 *)(iVar3 + 10), iVar10 + 0x1A,
                      (iVar9 + 0x9E + iVar4) - *(s16 *)(iVar3 + 10), iVar10 + 0x1A, 1, -0xC9);
        iVar8 = (iVar9 + 0xA1 + iVar4) - *(s16 *)(iVar3 + 10);
        ui_draw_line(0x35, 0x36, 0x6E, iVar8, iVar10 + 3, iVar8, iVar10 + 0x19, 1, -0xB5);
        iVar8 = (iVar9 + 0xA2 + iVar4) - *(s16 *)(iVar3 + 10);
        ui_draw_line(0x35, 0x36, 0x6E, iVar8, iVar10 + 4, iVar8, iVar10 + 0x18, 1, -0xB5);
        iVar8 = (iVar9 + 0xA3 + iVar4) - *(s16 *)(iVar3 + 10);
        ui_draw_line(0x35, 0x36, 0x6E, iVar8, iVar10 + 6, iVar8, iVar10 + 0x16, 1, -0xB5);
        ui_draw_line(200, 200, 100, iVar8, iVar10 + 6, iVar8, iVar10 + 0x16, 1, -0xC9);
        iVar8 = (iVar9 + 0xA0 + iVar4) - *(s16 *)(iVar3 + 10);
        ui_draw_line(200, 200, 100, iVar8, iVar10 + 3, iVar8, iVar10 + 4, 1, -0xC9);
        ui_draw_line(200, 200, 100, iVar8, iVar10 + 0x18, iVar8, iVar10 + 0x19, 1, -0xC9);
        iVar8 = (iVar9 + 0xA1 + iVar4) - *(s16 *)(iVar3 + 10);
        ui_draw_line(200, 200, 100, iVar8, iVar10 + 3, iVar8, iVar10 + 5, 1, -0xC9);
        ui_draw_line(200, 200, 100, iVar8, iVar10 + 0x17, iVar8, iVar10 + 0x19, 1, -0xC9);
        iVar8 = (iVar9 + 0xA2 + iVar4) - *(s16 *)(iVar3 + 10);
        ui_draw_line(200, 200, 100, iVar8, iVar10 + 4, iVar8, iVar10 + 7, 1, -0xC9);
        ui_draw_line(200, 200, 100, iVar8, iVar10 + 0x15, iVar8, iVar10 + 0x18, 1, -0xC9);
        ui_draw_line(200, 200, 100, (iVar9 + 0x9E + iVar4) - *(s16 *)(iVar3 + 10), iVar10 + 1,
                      (iVar9 + 0xA1 + iVar4) - *(s16 *)(iVar3 + 10), iVar10 + 1, 1, -0xC9);
        ui_draw_line(200, 200, 100, (iVar9 + 0x9E + iVar4) - *(s16 *)(iVar3 + 10), iVar10 + 0x19,
                      (iVar9 + 0xA1 + iVar4) - *(s16 *)(iVar3 + 10), iVar10 + 0x19, 1, -0xC9);
    }
    fStack_30 = GPF32(-0x5D44) * ((f32)((iVar9 + 0x8D) - *(s16 *)(iVar3 + 10)) + 14.5f) * 0.001953125f;
    fStack_2c = (f32)(iVar10 + 0xD) * 0.0022296545f * GPF32(-0x5D40);
    fStack_20 = GPF32(-0x4B10);
    fStack_1c = GPF32(-0x4B0C);
    fStack_18 = GPF32(-0x4B08);
    fStack_14 = GPF32(-0x4B04);
    fStack_10 = GPF32(-0x4B00);
    fStack_c = GPF32(-0x4AFC);
    fStack_4 = (f32)((s32)GP32(0xBD0) % 0x32) * 0.001f + 0.12f;
    iVar8 = GP32(0xBD0);
    if (iVar8 < 0) {
        iVar8 += 7;
    }
    fVar16 = (fStack_4 <= 1.0f) ? fStack_4 : 1.0f;
    fVar14 = (GPF32(-0x4AF8) <= 1.0f) ? GPF32(-0x4AF8) : 1.0f;
    fVar21 = (fStack_10 <= 1.0f) ? fStack_10 : 1.0f;
    fVar18 = (fStack_c <= 1.0f) ? fStack_c : 1.0f;
    fVar15 = (fStack_14 <= 1.0f) ? fStack_14 : 1.0f;
    fVar17 = (fStack_18 <= 1.0f) ? fStack_18 : 1.0f;
    fVar22 = (fStack_20 <= 1.0f) ? fStack_20 : 1.0f;
    fVar19 = (fStack_1c <= 1.0f) ? fStack_1c : 1.0f;
    iVar2 = *(s32 *)(GP32(0x33A0) + 0x1E00);
    if (iVar2 < 0xA0) {
        *(s32 *)(GP32(0x33A0) + 0x1E00) = iVar2 + 1;
        pfVar7 = (f32 *)(GP32(0x33A0) + iVar2 * 0x30);
        ((u32 *)pfVar7)[4] = ((s32)(fVar15 * 255.0f) << 25) |
                             (((s32)(fVar17 * 255.0f) & 0xFFU) << 16) |
                             ((s32)(fVar22 * 255.0f) & 0xFFU) |
                             (((s32)(fVar19 * 255.0f) & 0xFFU) << 8);
        ((u32 *)pfVar7)[5] = ((s32)(fVar16 * 255.0f) << 25) |
                             (((s32)(fVar14 * 255.0f) & 0xFFU) << 16) |
                             ((s32)(fVar21 * 255.0f) & 0xFFU) |
                             (((s32)(fVar18 * 255.0f) & 0xFFU) << 8);
        pfVar7[0] = fStack_30;
        pfVar7[1] = fStack_2c;
        pfVar7[2] = GPF32(-0x4B18);
        pfVar7[3] = GPF32(-0x4B14);
        pfVar7[6] = GPF32(-0x5D44) * 0.0390625f;
        pfVar7[7] = GPF32(-0x5D44) * 0.0234375f;
        pfVar7[8] = (f32)(iVar8 >> 3) * 0.017453292f;
        *(u8 *)(pfVar7 + 9) = 0;
        *((u8 *)pfVar7 + 0x26) = 0;
        *((u8 *)pfVar7 + 0x25) = 0xC;
    }
    fStack_30 -= 0.01f;
    iVar2 = *(s32 *)(GP32(0x33A0) + 0x1E00);
    if (iVar2 < 0xA0) {
        *(s32 *)(GP32(0x33A0) + 0x1E00) = iVar2 + 1;
        pfVar7 = (f32 *)(GP32(0x33A0) + iVar2 * 0x30);
        ((u32 *)pfVar7)[4] = ((s32)(fVar15 * 255.0f) << 25) |
                             (((s32)(fVar17 * 255.0f) & 0xFFU) << 16) |
                             ((s32)(fVar22 * 255.0f) & 0xFFU) |
                             (((s32)(fVar19 * 255.0f) & 0xFFU) << 8);
        ((u32 *)pfVar7)[5] = ((s32)(fVar16 * 255.0f) << 25) |
                             (((s32)(fVar14 * 255.0f) & 0xFFU) << 16) |
                             ((s32)(fVar21 * 255.0f) & 0xFFU) |
                             (((s32)(fVar18 * 255.0f) & 0xFFU) << 8);
        pfVar7[0] = fStack_30;
        pfVar7[1] = fStack_2c;
        pfVar7[2] = GPF32(-0x4B18);
        pfVar7[3] = GPF32(-0x4B14);
        pfVar7[6] = GPF32(-0x5D44) * 0.0234375f;
        pfVar7[7] = GPF32(-0x5D44) * 0.01953125f;
        pfVar7[8] = (f32)(iVar8 >> 3) * 0.017453292f;
        *(u8 *)(pfVar7 + 9) = 0;
        *((u8 *)pfVar7 + 0x26) = 0;
        *((u8 *)pfVar7 + 0x25) = 0xC;
    }
    if (*(s8 *)(param_4 + 0x18) == 1) {
        if (((s32)GP32(0xBD0) / 0x14) % 0x32 < 0x1A) {
            iVar8 = ((s32)GP32(0xBD0) / 0x14) % 0x32;
        } else {
            iVar8 = 0x32 - ((s32)GP32(0xBD0) / 0x14) % 0x32;
        }
        fVar14 = ((f32)iVar8 * 13.0f) / 25.0f;
        fStack_4 = fStack_4 * ((f32)*(s16 *)(param_4 + 0x1A) / 10000.0f) * 0.6f;
        fVar16 = (fStack_4 <= 1.0f) ? fStack_4 : 1.0f;
        fVar21 = (GPF32(-0x4AF8) <= 1.0f) ? GPF32(-0x4AF8) : 1.0f;
        fVar18 = (fStack_10 <= 1.0f) ? fStack_10 : 1.0f;
        fVar15 = (fStack_c <= 1.0f) ? fStack_c : 1.0f;
        fVar17 = (fStack_14 <= 1.0f) ? fStack_14 : 1.0f;
        fVar22 = (fStack_18 <= 1.0f) ? fStack_18 : 1.0f;
        fVar19 = (fStack_20 <= 1.0f) ? fStack_20 : 1.0f;
        fVar23 = (fStack_1c <= 1.0f) ? fStack_1c : 1.0f;
        iVar8 = *(s32 *)(GP32(0x33A0) + 0x1E00);
        if (iVar8 < 0xA0) {
            *(s32 *)(GP32(0x33A0) + 0x1E00) = iVar8 + 1;
            pfVar7 = (f32 *)(GP32(0x33A0) + iVar8 * 0x30);
            ((u32 *)pfVar7)[4] = ((s32)(fVar17 * 255.0f) << 25) |
                                 (((s32)(fVar22 * 255.0f) & 0xFFU) << 16) |
                                 ((s32)(fVar19 * 255.0f) & 0xFFU) |
                                 (((s32)(fVar23 * 255.0f) & 0xFFU) << 8);
            ((u32 *)pfVar7)[5] = ((s32)(fVar16 * 255.0f) << 25) |
                                 (((s32)(fVar21 * 255.0f) & 0xFFU) << 16) |
                                 ((s32)(fVar18 * 255.0f) & 0xFFU) |
                                 (((s32)(fVar15 * 255.0f) & 0xFFU) << 8);
            pfVar7[0] = fStack_30 - 0.02f;
            pfVar7[1] = fStack_2c;
            pfVar7[2] = GPF32(-0x4B18);
            pfVar7[3] = GPF32(-0x4B14);
            pfVar7[6] = GPF32(-0x5D44) * 0.0234375f;
            pfVar7[7] = GPF32(-0x5D44) * 0.0001953125f;
            pfVar7[8] = (f32)(s32)GP32(0xBD0) * 0.017453292f;
            *(u8 *)(pfVar7 + 9) = 0;
            *((u8 *)pfVar7 + 0x26) = 0;
            *((u8 *)pfVar7 + 0x25) = 0xC;
        }
        fStack_30 = (fStack_30 - 0.02f) + 0.029f;
        fStack_4 = ((f32)*(s16 *)(param_4 + 0x1A) / 10000.0f) * 0.07f;
        fVar21 = ((f32)*(s16 *)(param_4 + 0x1A) / 10000.0f) * 10.0f;
        fVar16 = (fStack_4 <= 1.0f) ? fStack_4 : 1.0f;
        fVar18 = (GPF32(-0x4AF8) <= 1.0f) ? GPF32(-0x4AF8) : 1.0f;
        fVar15 = (fStack_10 <= 1.0f) ? fStack_10 : 1.0f;
        fVar17 = (fStack_c <= 1.0f) ? fStack_c : 1.0f;
        fVar22 = (fStack_14 <= 1.0f) ? fStack_14 : 1.0f;
        fVar19 = (fStack_18 <= 1.0f) ? fStack_18 : 1.0f;
        fVar23 = (fStack_20 <= 1.0f) ? fStack_20 : 1.0f;
        fVar20 = (fStack_1c <= 1.0f) ? fStack_1c : 1.0f;
        iVar8 = *(s32 *)(GP32(0x33A0) + 0x1E00);
        if (iVar8 < 0xA0) {
            *(s32 *)(GP32(0x33A0) + 0x1E00) = iVar8 + 1;
            pfVar7 = (f32 *)(GP32(0x33A0) + iVar8 * 0x30);
            ((u32 *)pfVar7)[4] = ((s32)(fVar22 * 255.0f) << 25) |
                                 (((s32)(fVar19 * 255.0f) & 0xFFU) << 16) |
                                 ((s32)(fVar23 * 255.0f) & 0xFFU) |
                                 (((s32)(fVar20 * 255.0f) & 0xFFU) << 8);
            ((u32 *)pfVar7)[5] = ((s32)(fVar16 * 255.0f) << 25) |
                                 (((s32)(fVar18 * 255.0f) & 0xFFU) << 16) |
                                 ((s32)(fVar15 * 255.0f) & 0xFFU) |
                                 (((s32)(fVar17 * 255.0f) & 0xFFU) << 8);
            pfVar7[0] = fStack_30;
            pfVar7[1] = fStack_2c;
            pfVar7[2] = GPF32(-0x4B18);
            pfVar7[3] = GPF32(-0x4B14);
            pfVar7[6] = GPF32(-0x5D44) * (fVar14 + fVar21) * 0.001953125f;
            pfVar7[7] = GPF32(-0x5D44) * ((fVar14 - 2.0f) + fVar21) * 0.001953125f;
            pfVar7[8] = 0.0f;
            *(u8 *)(pfVar7 + 9) = 0;
            *((u8 *)pfVar7 + 0x26) = 0;
            *((u8 *)pfVar7 + 0x25) = 3;
        }
        iVar8 = *(s32 *)(GP32(0x33A0) + 0x1E00);
        if (iVar8 < 0xA0) {
            *(s32 *)(GP32(0x33A0) + 0x1E00) = iVar8 + 1;
            pfVar7 = (f32 *)(GP32(0x33A0) + iVar8 * 0x30);
            ((u32 *)pfVar7)[4] = ((s32)(fVar16 * 255.0f) << 25) |
                                 (((s32)(fVar18 * 255.0f) & 0xFFU) << 16) |
                                 ((s32)(fVar15 * 255.0f) & 0xFFU) |
                                 (((s32)(fVar17 * 255.0f) & 0xFFU) << 8);
            ((u32 *)pfVar7)[5] = ((s32)(fVar22 * 255.0f) << 25) |
                                 (((s32)(fVar19 * 255.0f) & 0xFFU) << 16) |
                                 ((s32)(fVar23 * 255.0f) & 0xFFU) |
                                 (((s32)(fVar20 * 255.0f) & 0xFFU) << 8);
            pfVar7[0] = fStack_30;
            pfVar7[1] = fStack_2c;
            pfVar7[2] = GPF32(-0x4B18);
            pfVar7[3] = GPF32(-0x4B14);
            pfVar7[6] = GPF32(-0x5D44) * ((fVar14 - 2.0f) + fVar21) * 0.001953125f;
            pfVar7[7] = GPF32(-0x5D44) * ((fVar14 - 4.0f) + fVar21) * 0.001953125f;
            pfVar7[8] = 0.0f;
            *(u8 *)(pfVar7 + 9) = 0;
            *((u8 *)pfVar7 + 0x26) = 0;
            *((u8 *)pfVar7 + 0x25) = 3;
        }
    }
    particle_sys_render(NULL);
    *(s32 *)(GP32(0x33A0) + 0x1E00) = 0;
    ui_draw_sprite_quad((f32)((iVar9 + 0x8B) - *(s16 *)(iVar3 + 10)), (f32)(iVar10 - 4),
                  (f32)((iVar9 + 0xAB) - *(s16 *)(iVar3 + 10)), (f32)(iVar10 + 0x1C), 0.0f, 10);
    ui_text_select_font(1);
    lVar6 = strcasecmp(param_5, D_001E8CD0);
    if (lVar6 == 0 || strcasecmp(param_5, D_001E8CF0) == 0 || strcasecmp(param_5, D_001E8D10) == 0) {
        text_set_advance_scale(1.0f);
        text_set_scale_xy(0.94f, 0.95f); /* 0x3F70A3D7, 0x3F733333 */
        iVar9 -= 4;
        iVar10 += 1;
    }
    auStack_51[1] = 0;
    uVar11 = 0;
    for (;;) {
        uVar5 = strlen(param_5);
        if (uVar5 <= uVar11) {
            break;
        }
        iVar8 = strlen(auStack_51 + 1);
        auStack_51[iVar8 + 2] = 0;
        uVar1 = param_5[uVar11];
        iVar8 = strlen(auStack_51 + 1);
        auStack_51[iVar8 + 1] = uVar1;
        iVar8 = text_get_width_px(auStack_51 + 1);
        if (iVar4 + ((iVar9 + 0x6A) - *(s16 *)(iVar3 + 10)) <= iVar9 + 0x6E + iVar8) {
            iVar4 = strlen(auStack_51 + 1);
            auStack_51[iVar4] = 0;
            break;
        }
        uVar11++;
    }
    ui_text_draw(5, 5, 5, (u32)(auStack_51 + 1), (iVar9 + 0xB9) - *(s16 *)(iVar3 + 10), iVar10 + 5, 0);
    ui_text_draw(uVar12, uVar12, uVar13, (u32)(auStack_51 + 1), (iVar9 + 0xB7) - *(s16 *)(iVar3 + 10), iVar10 + 3, 0);
    ui_text_select_font(1);
}
