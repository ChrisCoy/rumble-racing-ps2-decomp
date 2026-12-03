/* @orig func_00185960 0x00185960 */
#include "ps2types.h"

/*
 * func_00185960
 *
 * State handler / transition logic for game mode / race state.
 * Evaluates state conditions based on global struct tables, manages player slots,
 * scores, and state machine transition codes.
 */

/* Callee function declarations */
extern void strcpy(void *dst, void *src); /* func_0011AF44 */
extern s32 frontend_eval_unlocks(void); /* func_00186AB0 */
extern void frontend_build_race_roster(s32 param_1); /* func_001877D0 */
extern void ui_format_player_name(void *dst, void *src); /* func_001A4990 */
extern s32 frontend_find_cup_entry(s32 arg0); /* func_001A51F0 */

/* External data references */
extern u8 *D_0000120C;
extern s32 D_FFFF9980;
extern u8 D_00000A80[];
extern u8 D_00000BE0[];
extern u8 D_00228640[];
extern u8 D_0022870E;
extern u8 D_00228719;
extern u8 D_0022871A;
extern u8 D_0022871C;
extern u16 D_0022871E;
extern u8 D_00228885;
extern u8 D_00228886;
extern u8 D_00228887;
extern u8 D_00228888;
extern s8 D_00228889;
extern s8 D_0022888A;
extern u8 D_002288B0;
extern u8 D_002288B1;

s32 frontend_advance_state(void)
{
    s16 state;
    u8 *gp120c = (u8 *)D_0000120C;

    state = *(s16 *)gp120c;

    if (state == 0x5dc) {
        if (D_0022888A < D_00228889) {
            frontend_build_race_roster(0);
            return 0x7b6;
        }

        gp120c[0xa36] = 0;

        if (D_00228886 != 0) {
            s32 i;
            s32 offset = 0;

            for (i = 0; i < (s32)D_0022871A; i++) {
                s32 idx;
                s32 j;
                u8 *pA80;
                u8 *pA80_j;

                if (D_0022871A == 1) {
                    idx = frontend_find_cup_entry(0);
                } else {
                    if (i != 0) {
                        s32 r1 = frontend_find_cup_entry(-1);
                        s8 val1 = *(s8 *)(gp120c + r1 * 3 + 0xa11);
                        s32 r2 = frontend_find_cup_entry(-2);
                        s8 val2 = *(s8 *)(gp120c + r2 * 3 + 0xa11);
                        if (val1 == val2) {
                            break;
                        }
                    }
                    {
                        s32 r1 = frontend_find_cup_entry(-1);
                        s8 val1 = *(s8 *)(gp120c + r1 * 3 + 0xa11);
                        s32 r2 = frontend_find_cup_entry(-2);
                        s8 val2 = *(s8 *)(gp120c + r2 * 3 + 0xa11);

                        if (val1 < val2) {
                            if (i == 0) {
                                idx = frontend_find_cup_entry(0);
                            } else {
                                idx = frontend_find_cup_entry(1);
                            }
                        } else {
                            if (i == 0) {
                                idx = frontend_find_cup_entry(1);
                            } else {
                                idx = frontend_find_cup_entry(0);
                            }
                        }
                    }
                }

                pA80 = &D_00000A80[idx * 8];

                for (j = 0; j < 8; j++) {
                    pA80_j = &D_00000A80[j * 8];
                    if (j != idx && pA80_j[4] == pA80[4]) {
                        break;
                    }
                }

                pA80_j = &D_00000A80[j * 8];

                *(u8 *)(gp120c + offset + 0xa38) = 1;
                ui_format_player_name(gp120c + offset + 0xa39, &pA80_j[1]);
                *(u8 *)(gp120c + offset + 0xa42) = pA80_j[2];
                *(u8 *)(gp120c + offset + 0xa43) = pA80_j[3];
                ui_format_player_name(gp120c + offset + 0xa44, &pA80[1]);
                *(u8 *)(gp120c + offset + 0xa4d) = pA80[2];
                *(u8 *)(gp120c + offset + 0xa4e) = pA80[3];

                {
                    s32 r = frontend_find_cup_entry(-((s32)(s8)pA80[1] + 1));
                    if (*(s8 *)(gp120c + r * 3 + 0xa11) < 3) {
                        s8 c;
                        r = frontend_find_cup_entry(-((s32)(s8)pA80[1] + 1));
                        *(u8 *)(gp120c + offset + 0xa54) = *(u8 *)(gp120c + r * 3 + 0xa11);
                        *(s32 *)(gp120c + offset + 0xa50) = *(s32 *)(&D_00228640[idx * 0x18 + 0x14]) +
                                                            *(s32 *)(&D_00228640[j * 0x18 + 0x14]);
                        c = -1;
                        if ((s8)pA80_j[1] == -1) {
                            c = (s8)pA80[1];
                        }
                        *(s8 *)(gp120c + offset + 0xa55) = c;
                        gp120c[0xa36]++;
                    }
                }

                offset += 0x20;
            }
        } else {
            s32 i;
            s32 offset = 0;

            for (i = 0; i < (s32)D_0022871A; i++) {
                s32 idx;

                if (D_0022871A == 1) {
                    if (i == 0) {
                        idx = frontend_find_cup_entry(0);
                    } else {
                        idx = frontend_find_cup_entry(1);
                    }
                } else {
                    u8 b1;
                    s32 r1 = frontend_find_cup_entry(1);
                    b1 = D_00228640[r1 * 0x18 + 4];
                    idx = frontend_find_cup_entry(0);
                    if (D_00228640[idx * 0x18 + 4] < b1) {
                        if (i == 0) {
                            idx = frontend_find_cup_entry(0);
                        } else {
                            idx = frontend_find_cup_entry(1);
                        }
                    } else {
                        if (i == 0) {
                            idx = frontend_find_cup_entry(1);
                        } else {
                            idx = frontend_find_cup_entry(0);
                        }
                    }
                }

                if (D_00228640[idx * 0x18 + 4] > 2) {
                    break;
                }

                {
                    u8 *pA80 = &D_00000A80[idx * 8];

                    *(u8 *)(gp120c + offset + 0xa38) = 0;
                    ui_format_player_name(gp120c + offset + 0xa39, &pA80[1]);
                    *(u8 *)(gp120c + offset + 0xa42) = pA80[2];
                    *(u8 *)(gp120c + offset + 0xa43) = pA80[3];
                    *(u8 *)(gp120c + offset + 0xa54) = D_00228640[idx * 0x18 + 4];
                    *(s32 *)(gp120c + offset + 0xa50) = *(s32 *)(&D_00228640[idx * 0x18 + 0x14]);
                    *(s8 *)(gp120c + offset + 0xa55) = (s8)pA80[1];

                    offset += 0x20;
                    gp120c[0xa36]++;
                }
            }
        }

        if (gp120c[0xa36] != 0) {
            D_0022871E = 1;
            return 0x6a4;
        }

        if (frontend_eval_unlocks() != 0) {
            return 0x708;
        }
    } else if (state == 0x7d0) {
        if (D_FFFF9980 == 0xb) {
            return 0x76c;
        }

        if (frontend_eval_unlocks() != 0) {
            return 0x708;
        }
    } else if (state == 0x76c) {
        if (D_FFFF9980 == 0xb) {
            if (D_00228888 == 0) {
                s32 stackSlots[2];
                s32 stackFlags[2];
                s32 i;
                s32 offsetB = 0;

                stackSlots[1] = -1;
                D_00228719 = 0xff;
                stackSlots[0] = -1;
                D_0022870E = 0xff;
                stackFlags[1] = 0;
                stackFlags[0] = 0;

                for (i = 0; i < (s32)D_0022871A; i++) {
                    s32 r = frontend_find_cup_entry(i);
                    u8 *entry = &D_00228640[r * 0x18];

                    if (entry[4] != 0) {
                        if (D_0022871C == 3) {
                            s32 j;
                            s32 base = (D_002288B0 * 22 + D_002288B1 * 10 + D_002288B1) * 16 + 0x90;

                            for (j = 9; j >= 0; j--) {
                                u32 tableVal = *(u32 *)(&D_00228640[base + 0x288]);
                                if (tableVal == 0 || *(u32 *)&entry[8] < tableVal) {
                                    stackSlots[i] = j;
                                } else if (*(u32 *)&entry[8] == tableVal &&
                                           *(u32 *)&entry[0xc] < *(u16 *)(&D_00228640[base + 0x286])) {
                                    stackSlots[i] = j;
                                }
                                base -= 0x10;
                            }
                        }

                        {
                            u32 checkVal = *(u16 *)(&D_00228640[((D_002288B0 * 22 + D_002288B1 * 10 + D_002288B1) * 16) + 0x326]);
                            if (checkVal == 0 || *(u32 *)&entry[0xc] < checkVal) {
                                stackFlags[i] = 1;
                            }
                        }

                        if (stackSlots[i] >= 0) {
                            s32 k;
                            s32 shiftBase;

                            if (i == 1) {
                                if (stackSlots[0] == 9) {
                                    stackSlots[0] = -1;
                                } else {
                                    s32 v = stackSlots[0];
                                    if (v > 98) {
                                        v -= 100;
                                    }
                                    if (v >= stackSlots[1]) {
                                        stackSlots[0]++;
                                    }
                                }
                            }

                            shiftBase = 0x90;
                            for (k = 9; k > stackSlots[i]; k--) {
                                s32 src = (D_002288B0 * 22 + D_002288B1 * 10 + D_002288B1) * 16 + shiftBase;
                                shiftBase -= 0x10;
                                *(u32 *)&D_00228640[src + 0x27c] = *(u32 *)&D_00228640[src + 0x26c];
                                *(u32 *)&D_00228640[src + 0x280] = *(u32 *)&D_00228640[src + 0x270];
                                *(u32 *)&D_00228640[src + 0x284] = *(u32 *)&D_00228640[src + 0x274];
                                *(u32 *)&D_00228640[src + 0x288] = *(u32 *)&D_00228640[src + 0x278];
                            }

                            {
                                s32 dest = stackSlots[i] * 0x10 +
                                           (D_002288B0 * 22 + D_002288B1 * 10 + D_002288B1) * 16;
                                strcpy(&D_00228640[dest + 0x27c], &D_00228640[offsetB + 0xc4]);
                                *(u32 *)&D_00228640[dest + 0x288] = *(u32 *)&entry[8];
                                *(u16 *)&D_00228640[dest + 0x286] = *(u16 *)&entry[0xc];
                            }
                        }

                        if (stackFlags[i] != 0) {
                            s32 dest;
                            if (i == 1 && stackFlags[0] != 0) {
                                stackFlags[0] = 0;
                                stackSlots[0] -= 100;
                            }
                            dest = (D_002288B0 * 22 + D_002288B1 * 10 + D_002288B1) * 16;
                            strcpy(&D_00228640[dest + 0x31c], &D_00228640[offsetB + 0xc4]);
                            *(u32 *)&D_00228640[dest + 0x328] = *(u32 *)&entry[8];
                            *(u16 *)&D_00228640[dest + 0x326] = *(u16 *)&entry[0xc];
                            stackSlots[i] += 100;
                        }
                    }

                    offsetB += 0xb;
                }

                D_0022870E = (u8)stackSlots[0];
                D_00228719 = (u8)stackSlots[1];

                if ((s8)D_0022870E >= 0 || (s8)D_00228719 >= 0) {
                    s32 count;
                    s32 m;

                    D_0022871E = 1;
                    count = ((s8)D_0022870E >= 0) + ((s8)D_00228719 >= 0);
                    gp120c[0x918] = count;

                    if ((s8)D_0022870E == -1) {
                        gp120c[0x91b] = 1;
                        gp120c[0x91c] = 0;
                    } else {
                        gp120c[0x91b] = 0;
                        gp120c[0x91c] = 1;
                    }

                    if (D_00228887 != 0) {
                        return 0x578;
                    }

                    for (m = 0; m < (s32)gp120c[0x918]; m++) {
                        u8 idx2 = gp120c[0x91b + m];
                        s32 slot = stackSlots[idx2];
                        if (slot < 100) {
                            gp120c[0x919 + idx2] = (slot == 99) ? 3 : 2;
                        } else {
                            gp120c[0x919 + idx2] = 4;
                        }
                    }

                    return 0x44c;
                }
            } else {
                s32 stackSlots[2];
                s32 i;
                s32 offsetB = 0;
                u8 *pBe0 = D_00000BE0;

                stackSlots[1] = -1;
                D_00228719 = 0xff;
                stackSlots[0] = -1;
                D_0022870E = 0xff;

                for (i = 0; i < (s32)D_0022871A; i++, pBe0 += 0x5c, offsetB += 0xb) {
                    s32 r = frontend_find_cup_entry(i);

                    if (D_00228640[r * 0x18 + 4] != 0 && *(s32 *)&pBe0[0x4c] > 0) {
                        s32 j;
                        s32 base = D_002288B0 * 400 + D_002288B1 * 200 + 0xb4;

                        for (j = 9; j >= 0; j--) {
                            if (*(s32 *)(&D_00228640[base + 0xd88]) < *(s32 *)&pBe0[0x4c]) {
                                stackSlots[i] = j;
                            }
                            base -= 0x14;
                        }

                        if (stackSlots[i] >= 0) {
                            s32 k;
                            s32 shiftBase;

                            if (i == 1) {
                                if (stackSlots[0] == 9) {
                                    stackSlots[0] = -1;
                                } else if (stackSlots[0] >= stackSlots[1]) {
                                    stackSlots[0]++;
                                }
                            }

                            shiftBase = 0xb4;
                            for (k = 9; k > stackSlots[i]; k--) {
                                s32 src = D_002288B0 * 400 + D_002288B1 * 200 + shiftBase;
                                shiftBase -= 0x14;
                                *(u32 *)&D_00228640[src + 0xd7c] = *(u32 *)&D_00228640[src + 0xd68];
                                *(u32 *)&D_00228640[src + 0xd80] = *(u32 *)&D_00228640[src + 0xd6c];
                                *(u32 *)&D_00228640[src + 0xd84] = *(u32 *)&D_00228640[src + 0xd70];
                                *(u32 *)&D_00228640[src + 0xd88] = *(u32 *)&D_00228640[src + 0xd74];
                                *(u32 *)&D_00228640[src + 0xd8c] = *(u32 *)&D_00228640[src + 0xd78];
                            }

                            {
                                s32 dest = stackSlots[i] * 0x14 + D_002288B0 * 400 + D_002288B1 * 200;
                                strcpy(&D_00228640[dest + 0xd7c], &D_00228640[offsetB + 0xc4]);
                                *(u32 *)&D_00228640[dest + 0xd8c] = *(u32 *)&D_00228640[r * 0x18 + 8];
                                *(s32 *)&D_00228640[dest + 0xd88] = *(s32 *)&pBe0[0x4c];
                            }
                        }
                    }
                }

                D_0022870E = (u8)stackSlots[0];
                D_00228719 = (u8)stackSlots[1];

                if ((s8)D_0022870E >= 0 || (s8)D_00228719 >= 0) {
                    s32 count;
                    s32 m;

                    D_0022871E = 1;
                    count = ((s8)D_0022870E >= 0) + ((s8)D_00228719 >= 0);
                    gp120c[0x918] = count;

                    if ((s8)D_0022870E == -1) {
                        gp120c[0x91b] = 1;
                        gp120c[0x91c] = 0;
                    } else {
                        gp120c[0x91b] = 0;
                        gp120c[0x91c] = 1;
                    }

                    for (m = 0; m < (s32)gp120c[0x918]; m++) {
                        gp120c[0x919 + gp120c[0x91b + m]] = 5;
                    }

                    return 0x44c;
                }
            }

            if (D_00228887 != 0) {
                return 0x5dc;
            }

            if (frontend_eval_unlocks() != 0) {
                return 0x708;
            }
        } else {
            if (frontend_eval_unlocks() != 0) {
                return 0x708;
            }
        }
    } else if (state == 0x6a4) {
        if (frontend_eval_unlocks() != 0) {
            return 0x708;
        }
    } else if (state == 0x578) {
        if (D_00228887 != 0) {
            return 0x5dc;
        }

        if (frontend_eval_unlocks() != 0) {
            return 0x708;
        }
    } else if (state != 0x708) {
        return state;
    }

    if (D_0022871A == 1) {
        *(u8 *)(gp120c + D_00228885 * 0x20 + 0xbfd) = 1;
    } else if (D_0022871A == 2) {
        *(u8 *)(gp120c + D_00228885 * 0x20 + 0xc9d) = 1;
    }

    if ((s8)gp120c[0xafc] == -1) {
        return 600;
    }

    return 100;
}
