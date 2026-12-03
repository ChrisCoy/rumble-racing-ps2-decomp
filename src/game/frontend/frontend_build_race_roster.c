/* @orig func_001877D0 0x001877D0 */
#include "ps2types.h"

extern u32 math_rand_next_a(void); /* func_00127ED0 */
extern void *ui_string_get(s32); /* func_001A75A0 */
extern void strcpy(void *, void *); /* func_0011AF44 */
extern u8 frontend_pick_opponent_car(s32, s32); /* func_00187560 */
extern s32 frontend_count_unlocked_class(s32, s32); /* func_00187690 */
extern s8 frontend_get_car_unlock(u8, u8); /* func_001A52B0 */
extern s32 frontend_find_cup_entry(s32); /* func_001A51F0 */
extern void frontend_sync_pad_config(s32, s32, s32); /* func_001A5340 */

extern u8 D_0022871A;
extern u8 D_0022871C;
extern s8 D_0022870D;
extern s8 D_00228718;
extern u8 D_00228704[];
extern u8 D_0022870F[];
extern s8 D_00228887;
extern s8 D_0022888A;
extern s8 D_00228722;
extern s8 D_00228889;
extern u8 D_00228640[];
extern u8 D_001EBA20[];
extern s8 D_001EBA24[];
extern u8 D_002288B0;
extern u8 D_002288B1;
extern u8 D_002288B2;
extern s8 D_0022871B;
extern s8 D_00228896;
extern u8 D_00228897;
extern u8 D_00228895;
extern u8 D_00228891;
extern u8 D_00228892;
extern s8 D_00228886;
extern s8 D_00228888;
extern s8 D_00228721;
extern u8 D_00228875;
extern u8 D_00228876;
extern s8 D_00228742;
extern s8 D_00228743;
extern s8 D_00228744;
extern u8 D_001EAC84[];
extern s8 D_001EAC86[];
extern u8 D_001EAC87[];
extern s16 D_001EBBE0[];
extern s8 D_00228644;
extern s8 D_0022865C;
extern u8 D_001EBCD8[];
extern s8 D_0022A040;
extern u32 D_0022873C;
extern u16 D_00228740;
extern u32 D_001EBC30[];
extern u8 D_0022888B[];
extern u8 D_0022888E[];
extern void *D_001EB9C4[];
extern u8 D_00228724[];

void frontend_build_race_roster(s32 param_1) {
    u8 uVar4;
    s8 cVar5;
    s32 iVar6;
    void *uVar7;
    u8 bVar8;
    s16 *psVar10;
    s32 iVar11;
    s32 iVar12;
    s32 lVar13;
    u32 uVar15;
    s32 iVar17;
    u32 uVar18;
    u8 bVar21;
    s32 iVar22;
    s32 iVar23;
    s32 iVar24;
    u32 unaff_s0_lo = 0;
    u32 uVar25;
    u8 bVar26;
    u32 uVar27;
    u32 uVar28;
    u32 auStack_c0[48];

    iVar11 = GP32(0x120C);
    uVar25 = (u32)D_0022871A;
    GP16(0x121C) = (u16)math_rand_next_a();
    if (param_1 == 0) {
        if (D_0022870D == 0) {
            uVar7 = ui_string_get(4000);
            strcpy(D_00228704, uVar7);
        }
        if (D_00228718 == 0) {
            uVar7 = ui_string_get(0xFA1);
            strcpy(D_0022870F, uVar7);
        }
    }
    if (D_00228887 != 0 && D_0022888A == 0 && D_00228722 == 0) {
        D_00228889 = 3;
        iVar17 = (s32)D_00228640;
        iVar6 = 0;
        for (lVar13 = 0; lVar13 < D_00228889; lVar13++) {
            *(u8 *)(iVar17 + 0x24B) = D_001EBA20[iVar6 + (u32)D_002288B0 * 0x20];
            iVar23 = iVar6 + (u32)D_002288B0 * 0x20;
            iVar6 += 8;
            *(s8 *)(iVar17 + 0x24E) = D_001EBA24[iVar23] - 1;
            iVar17 += 1;
        }
    }
    if (D_00228887 == 0 || D_0022888A == 0 || param_1 != 0) {
        if (param_1 == 0) {
            if (D_0022871B == 14) {
                GP8(0xA80) = 2;
                D_0022871C = 1;
            } else if (D_0022871B == 13) {
                GP8(0xA80) = 2;
                D_0022871C = 3;
            } else if (D_0022871B == 8) {
                GP8(0xA80) = (u8)(D_00228896 << 1);
                D_0022871C = D_00228897;
            } else if (D_0022871B == 7) {
                GP8(0xA80) = D_00228895;
                D_0022871C = D_00228897;
            } else if (D_0022871B == 6) {
                GP8(0xA80) = 2;
                D_0022871C = 1;
            } else if (D_0022871B == 5) {
                GP8(0xA80) = 1;
                D_0022871C = 3;
            } else if (D_0022871B == 0) {
                GP8(0xA80) = D_00228891;
                D_0022871C = D_00228892;
            } else {
                GP8(0xA80) = 8;
                D_0022871C = 3;
            }
        } else {
            D_00228722 = 1;
            D_0022871C = 3;
            D_00228886 = 0;
            GP8(0xA80) = 8;
            D_00228887 = 0;
            D_0022871B = 0;
            GP8(0xA84) = 100;
            *(u8 *)(iVar11 + 0xA1C) = 0;
            GP8(0xACF) = 0;
            uVar25 = 0;
            unaff_s0_lo = 0;
            GP16(0x1306) = (s16)(math_rand_next_a() & 7);
            D_002288B0 = (u8)GP16(0x1306);
            D_002288B1 = (u8)(math_rand_next_a() & 1);
            if (D_002288B0 == 7 && D_002288B1 != 0) {
                D_002288B0 = (u8)(math_rand_next_a() % 7U);
            }
            ((u32 *)GP32(0xAD0))[9] = (u32)(D_00228721 != 3);
        }
        u8 *baseA80 = &GP8(0xA80);
        for (iVar6 = 0; iVar6 < (s32)baseA80[0]; iVar6++) {
            baseA80[iVar6 * 8 + 7] = 0;
        }
        bVar21 = D_00228875;
        for (iVar17 = 1; iVar17 < (s32)baseA80[0]; iVar17++) {
            baseA80[iVar17 * 8 + 7] |= 4;
        }
        GP32(0x1218) = 0;
        if (param_1 == 0) {
            unaff_s0_lo = uVar25;
            while ((s32)unaff_s0_lo < (s32)baseA80[0] && baseA80[unaff_s0_lo * 8 + 4] != 'd') {
                unaff_s0_lo++;
            }
        }
        for (uVar15 = uVar25; (s32)uVar15 < (s32)baseA80[0]; uVar15++) {
            baseA80[uVar15 * 8 + 5] = bVar21;
        }
        if (D_00228887 == 0) {
            if (D_00228722 == 0) {
                uVar15 = baseA80[3];
                if (uVar25 == 2 && uVar15 < baseA80[0xB]) {
                    uVar15 = baseA80[0xB];
                }
            } else {
                u32 cnt = (D_00228743 == 1) + (D_00228742 == 1) + (D_00228744 == 1);
                uVar15 = math_rand_next_a() % cnt;
            }
            if ((s32)uVar15 < 0) uVar15 = 0;
            else if ((s32)uVar15 > 2) uVar15 = 2;

            for (uVar18 = unaff_s0_lo; (s32)uVar18 < (s32)baseA80[0]; uVar18++) {
                baseA80[uVar18 * 8 + 3] = (u8)uVar15;
                for (;;) {
                    do {
                        if (uVar25 == 2 && uVar18 == (u32)baseA80[0] - 1) {
                            if ((math_rand_next_a() % 0x65U) < 0x3C) {
                                uVar4 = frontend_pick_opponent_car(5, -1);
                            } else {
                                uVar4 = frontend_pick_opponent_car(6, -1);
                            }
                            baseA80[uVar18 * 8 + 2] = uVar4;
                        } else if (D_00228722 == 0) {
                            if (uVar25 == 1) {
                                if (uVar18 == unaff_s0_lo + 1) {
                                    if ((math_rand_next_a() % 0x65U) < 0x46) {
                                        uVar4 = frontend_pick_opponent_car(1, -1);
                                    } else {
                                        uVar4 = frontend_pick_opponent_car(2, -1);
                                    }
                                } else {
                                    uVar4 = frontend_pick_opponent_car(uVar18 - unaff_s0_lo, -1);
                                }
                            } else {
                                uVar4 = frontend_pick_opponent_car((uVar18 - unaff_s0_lo) + 1, -1);
                            }
                            baseA80[uVar18 * 8 + 2] = uVar4;
                        } else {
                            baseA80[uVar18 * 8 + 2] = (u8)(math_rand_next_a() % 0x24U);
                        }
                        iVar17 = frontend_count_unlocked_class(*(u16 *)(D_001EAC84 + (u32)baseA80[uVar18 * 8 + 2] * 0x1C), (s32)uVar15);
                        for (iVar23 = 0; iVar23 < (s32)uVar18; iVar23++) {
                            if (*(u16 *)(D_001EAC84 + (u32)baseA80[uVar18 * 8 + 2] * 0x1C) ==
                                *(u16 *)(D_001EAC84 + (u32)baseA80[iVar23 * 8 + 2] * 0x1C)) {
                                iVar17--;
                            }
                        }
                    } while (iVar17 > 0 && frontend_get_car_unlock(baseA80[uVar18 * 8 + 2], baseA80[uVar18 * 8 + 3]) == 0);
                    s32 dup = 0;
                    for (iVar17 = 0; iVar17 < (s32)uVar18; iVar17++) {
                        if (baseA80[uVar18 * 8 + 2] == baseA80[iVar17 * 8 + 2]) {
                            dup = 1;
                            break;
                        }
                    }
                    if (!dup) break;
                }
                baseA80[uVar18 * 8 + 1] = 0xFF;
                baseA80[uVar18 * 8 + 4] = (u8)uVar18;
            }
        } else {
            bVar8 = baseA80[3];
            if (uVar25 == 2 && bVar8 < baseA80[0xB]) {
                bVar8 = baseA80[0xB];
            }
            if (D_002288B2 < 3) bVar26 = 0;
            else if (D_002288B2 < 7) bVar26 = 1;
            else bVar26 = 2;
            if (bVar8 <= bVar26) bVar8 = bVar26;
            psVar10 = &D_001EBBE0[(u32)D_002288B2 * 3];
            for (iVar6 = 0; iVar6 < 3; iVar6++) {
                if (psVar10[iVar6] != -1) {
                    GP32(0x1218) += 1;
                }
            }
            for (uVar15 = unaff_s0_lo; (s32)uVar15 < (s32)baseA80[0]; uVar15++) {
                baseA80[uVar15 * 8 + 3] = bVar8;
                iVar17 = (s32)(uVar15 - unaff_s0_lo) + 1;
                baseA80[uVar15 * 8 + 5] = bVar21;
                for (;;) {
                    do {
                        GP8(0x1214) = 0;
                        if (uVar25 == 2 && uVar15 == (u32)baseA80[0] - 1) {
                            if ((math_rand_next_a() % 0x65U) < 0x3C) {
                                uVar4 = frontend_pick_opponent_car(5, -1);
                            } else {
                                uVar4 = frontend_pick_opponent_car(6, -1);
                            }
                        } else if (iVar17 < 7) {
                            uVar4 = frontend_pick_opponent_car(iVar17, -1);
                        } else {
                            uVar4 = frontend_pick_opponent_car((math_rand_next_a() & 1) + 3, -1);
                        }
                        baseA80[uVar15 * 8 + 2] = uVar4;
                        iVar23 = frontend_count_unlocked_class(*(u16 *)(D_001EAC84 + (u32)uVar4 * 0x1C), bVar8);
                        for (iVar12 = 0; iVar12 < (s32)uVar15; iVar12++) {
                            if (*(u16 *)(D_001EAC84 + (u32)uVar4 * 0x1C) == *(u16 *)(D_001EAC84 + (u32)baseA80[iVar12 * 8 + 2] * 0x1C)) {
                                iVar23--;
                            }
                        }
                    } while (iVar23 > 0 && GP8(0x1214) == 0 && frontend_get_car_unlock(baseA80[uVar15 * 8 + 2], baseA80[uVar15 * 8 + 3]) == 0);
                    s32 dup = 0;
                    for (iVar23 = 0; iVar23 < (s32)uVar15; iVar23++) {
                        if (baseA80[uVar15 * 8 + 2] == baseA80[iVar23 * 8 + 2]) {
                            dup = 1;
                            break;
                        }
                    }
                    if (!dup) break;
                }
                baseA80[uVar15 * 8 + 1] = 0xFF;
                baseA80[uVar15 * 8 + 4] = (u8)uVar15;
            }
        }
        for (iVar17 = 0; iVar17 < 8; iVar17++) {
            D_00228640[iVar17 * 0x18 + 0x11] = 0;
            *(u32 *)(&D_00228640[iVar17 * 0x18 + 0x14]) = 0;
        }
        if (D_00228886 != 0) {
            for (iVar17 = 0; iVar17 < ((s32)baseA80[0] >> 1); iVar17++) {
                baseA80[iVar17 * 16 + 4] = (u8)iVar17;
                baseA80[iVar17 * 16 + 12] = (u8)iVar17;
            }
        }
        if (D_0022871B == 10 || (GP32(0x1218) = (s32)uVar25, D_0022871B == 3)) {
            GP32(0x1218) = (s32)(uVar25 << 1);
        }
        if (D_00228722 == 0) {
            if (D_0022871B == 6) {
                baseA80[0xF] |= 1;
            } else if (D_00228887 == 0) {
                u32 baseIdx = (*(s8 *)(iVar11 + 0xA1C) == 0) ? unaff_s0_lo : (u32)GP32(0x1218);
                if (D_0022871B == 8) {
                    if ((s32)baseIdx < 8) baseA80[baseIdx * 8 + 7] |= 1;
                    if ((s32)(baseIdx + 1) < 8) baseA80[baseIdx * 8 + 0xF] |= 1;
                    if ((s32)(baseIdx + 2) < 8) baseA80[baseIdx * 8 + 0x17] |= 2;
                    if ((s32)(baseIdx + 3) < 8) baseA80[baseIdx * 8 + 0x1F] |= 2;
                } else {
                    if ((s32)baseIdx < 8) baseA80[baseIdx * 8 + 7] |= 1;
                    if ((s32)(baseIdx + 1) < 8) baseA80[baseIdx * 8 + 0xF] |= 2;
                }
            } else if (D_0022871B == 11) {
                baseA80[unaff_s0_lo * 8 + 7] |= 1;
                baseA80[unaff_s0_lo * 8 + 0xF] |= 1;
                baseA80[unaff_s0_lo * 8 + 0x17] |= 2;
                baseA80[unaff_s0_lo * 8 + 0x1F] |= 2;
            } else {
                baseA80[unaff_s0_lo * 8 + 7] |= 1;
                baseA80[unaff_s0_lo * 8 + 0xF] |= 2;
            }
        } else {
            baseA80[7] |= 1;
            baseA80[0xF] |= 2;
        }
        uVar15 = baseA80[0];
        D_00228644 = (s8)(uVar15 - 1);
        if (D_0022871A == 2) {
            D_0022865C = (s8)(uVar15 - 2);
        }
        GP32(0x1218) = 0;
        for (uVar18 = D_0022871A; (s32)uVar18 < (s32)uVar15; uVar18++) {
            D_00228640[uVar18 * 0x18 + 4] = 99;
        }
        for (uVar18 = D_0022871A; (s32)uVar18 < (s32)baseA80[0]; uVar18++) {
            if ((baseA80[uVar18 * 8 + 7] & 1) != 0) {
                D_00228640[uVar18 * 0x18 + 4] = (u8)GP32(0x1218);
                GP32(0x1218) += 1;
            }
        }
        for (uVar18 = D_0022871A; (s32)uVar18 < (s32)baseA80[0]; uVar18++) {
            if ((baseA80[uVar18 * 8 + 7] & 2) != 0) {
                D_00228640[uVar18 * 0x18 + 4] = (u8)GP32(0x1218);
                GP32(0x1218) += 1;
            }
        }
        uVar15 = baseA80[0];
        iVar11 = GP32(0x1218);
        for (;;) {
            uVar18 = D_0022871A;
            if ((s32)(uVar15 - uVar18) <= iVar11) break;
            for (uVar27 = uVar18; (s32)uVar27 < (s32)uVar15; uVar27++) {
                if (D_00228640[uVar27 * 0x18 + 4] == 99) {
                    uVar28 = uVar18;
                    while ((s32)uVar28 < (s32)uVar15 &&
                           (uVar28 == uVar27 || D_00228640[uVar28 * 0x18 + 4] != 99 ||
                            D_001EAC87[(u32)baseA80[uVar28 * 8 + 2] * 0x1C] <=
                            D_001EAC87[(u32)baseA80[uVar27 * 8 + 2] * 0x1C])) {
                        uVar28++;
                    }
                    if (uVar28 == uVar15) {
                        D_00228640[uVar27 * 0x18 + 4] = (u8)iVar11;
                        break;
                    }
                }
            }
            iVar11++;
        }
        for (iVar17 = 0; iVar17 < (s32)baseA80[0]; iVar17++) {
            uVar15 = D_00228640[iVar17 * 0x18 + 4];
            u32 *src = (u32 *)(&D_00228640[iVar17 * 0x18 + 4]);
            for (s32 k = 0; k < 6; k++) {
                auStack_c0[uVar15 * 6 + k] = src[k];
            }
            u8 *dst = (u8 *)(GP32(0x120C) + uVar15 * 8 + 0x462);
            for (s32 k = 0; k < 8; k++) {
                dst[k] = baseA80[iVar17 * 8 + 1 + k];
            }
        }
        for (iVar23 = 0; iVar23 < (s32)baseA80[0]; iVar23++) {
            u32 *dst = (u32 *)(&D_00228640[iVar23 * 0x18 + 4]);
            for (s32 k = 0; k < 6; k++) {
                dst[k] = auStack_c0[iVar23 * 6 + k];
            }
            u8 *src = (u8 *)(GP32(0x120C) + iVar23 * 8 + 0x462);
            for (s32 k = 0; k < 8; k++) {
                baseA80[iVar23 * 8 + 1 + k] = src[k];
            }
        }
        for (iVar6 = 0; iVar6 < (s32)baseA80[0]; iVar6++) {
            baseA80[iVar6 * 8 + 6] = baseA80[iVar6 * 8 + 3] + D_001EAC86[(u32)baseA80[iVar6 * 8 + 2] * 0x1C] * 3;
        }
        if (param_1 == 0) {
            iVar11 = frontend_find_cup_entry(0);
            GP8(0x12B0) = baseA80[iVar11 * 8 + 4];
            if (uVar25 == 2) {
                iVar11 = frontend_find_cup_entry(1);
                GP8(0x12B1) = baseA80[iVar11 * 8 + 4];
            }
            uVar15 = 0;
            for (iVar6 = 0x16; iVar6 < 0x24; iVar6++) {
                if ((&D_00228742)[(u32)D_001EBCD8[iVar6 - 0x16] * 3] == 1) {
                    uVar15 |= 1U << ((iVar6 - 0x16) & 0x1F);
                }
            }
            ((u32 *)GP32(0xAD0))[8] = uVar15;
        } else {
            uVar18 = 0;
            uVar15 = 0;
            for (iVar11 = 0x16; iVar11 < 0x24; iVar11 += 2) {
                uVar18 |= (1U << (uVar15 & 0x1F)) | (1U << ((iVar11 - 0x15) & 0x1F));
                uVar15 = iVar11 - 0x14;
            }
            ((u32 *)GP32(0xAD0))[8] = uVar18;
        }
    }
    u32 *pAD0 = (u32 *)GP32(0xAD0);
    pAD0[10] = (u32)(D_00228888 != 0);
    pAD0[0] = (u32)D_00228875;
    pAD0[2] = uVar25;
    pAD0[3] = (u32)D_0022871C;
    pAD0[13] = (s32)D_0022A040 - 1;
    if (param_1 == 0) {
        frontend_sync_pad_config(-1, 0, 0);
        for (iVar11 = 0; iVar11 < (s32)uVar25; iVar11++) {
            frontend_sync_pad_config(iVar11, (s8)D_00228640[iVar11 + 0x1A02], D_00228640[iVar11 + 0x1A04]);
        }
        pAD0[9] = (D_00228888 == 0) ? (u32)D_00228876 : 0;
        GP8(0xACF) = (uVar25 == 2);
    }
    if (D_00228887 != 0) {
        D_0022873C = D_001EBC30[(u32)D_002288B2 + (u32)D_00228875 * 13];
        D_002288B0 = D_0022888B[(s32)D_0022888A];
        D_002288B1 = D_0022888E[(s32)D_0022888A];
        D_0022888A += 1;
        GP16(0x1306) = (s16)D_002288B0;
        strcpy(&GP8(0x12C0), D_001EB9C4[GP16(0x1306) * 3 + D_002288B1]);
        strcpy(D_00228724, *(void **)(&GP8(0x1230) + D_002288B1 * 4 + GP16(0x1306) * 8));
        return;
    }
    if (D_00228888 != 0) {
        D_00228740 = 0xB4;
    }
    if (D_00228875 == 1) {
        D_0022873C = 0x3E99999A;
    } else if (D_00228875 == 0) {
        D_0022873C = 0;
    } else {
        D_0022873C = 0x3F333333;
    }
    GP16(0x1306) = (s16)D_002288B0;
    strcpy(&GP8(0x12C0), D_001EB9C4[GP16(0x1306) * 3 + D_002288B1]);
    strcpy(D_00228724, *(void **)(&GP8(0x1230) + D_002288B1 * 4 + GP16(0x1306) * 8));
}
