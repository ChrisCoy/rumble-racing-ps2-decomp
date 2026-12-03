/* @orig func_001C3070 0x001C3070 */
#include "ps2types.h"

typedef struct {
    u8 unk0;
    u8 unk1;
    u8 pad2[2];
    u32 unk4;
    u32 unk8;
    u32 unkC;
    u32 unk10;
} Entry;

extern s32 D_001F4B98;
extern s32 D_00245410;
extern s32 D_00245414;
extern s32 D_00245418;
extern s32 D_0024541C;
extern u32 D_00245420;
extern u32 D_00245424;
extern u32 D_00245428;
extern u8 D_0024542C;
extern s32 D_00245430;
extern u8 D_00245434;
extern u8 D_00245435;
extern u32 D_00245444;
extern s32 D_0024544C;
extern s32 *D_00245450;
extern u32 D_00245C5C;
extern s32 *D_00245C60;
extern s32 *D_00245C70;
extern s32 D_00245C74;
extern s32 *D_00245C80;
extern s32 *D_00245C84;
extern Entry D_00245C88[];

extern s32 sceMcSync(s32, s32, s32 *);
extern void memcard_start_get_info(u32, u32);
extern u8 memcard_flush(u32);
extern void memcard_dispatch_cmd(void);

/*
 * func_001C3070
 * Handles status updates and transitions for memory card / system state.
 */
void memcard_poll(void) {
    if (D_001F4B98 == 1) {
        if (D_00245410 != 0) {
            s32 status;
            s32 res = sceMcSync(1, 0, &status);
            if (res != 0) {
                Entry *entry;
                D_00245410 = 0;
                entry = (Entry *)((u8 *)&D_00245410 + (D_00245414 + D_00245418) * sizeof(Entry) + 0x878);

                if (res == 1) {
                    switch (D_0024542C) {
                    case 1:
                        if (D_0024541C != 0) {
                            D_0024541C--;
                        }
                        if (status == -2) {
                            entry->unk1 = (u8)D_00245420;
                            entry->unk10 = 0;
                            entry->unk0 = 2;
                            entry->unkC = 0;
                        } else if (status == -1) {
                            entry->unk1 = (u8)D_00245420;
                            entry->unk10 = D_00245428;
                            entry->unk0 = 2;
                            entry->unkC = D_00245424;
                        } else if (status == 0) {
                            entry->unk0 = 2;
                            entry->unk1 = (u8)D_00245420;
                            entry->unk10 = D_00245428;
                            if (entry->unk10 != 0) {
                                entry->unkC = D_00245424;
                            } else {
                                entry->unkC = 0;
                            }
                        } else if (entry->unk1 != 0) {
                            entry->unk1 = 0;
                            entry->unk10 = 0;
                            entry->unk0 = 0;
                            entry->unkC = 0;
                        }
                        break;

                    case 2:
                        entry->unk0 = 2;
                        if (status < 0) {
                            D_00245434 = 3;
                            if (status == -7) {
                                D_00245435 = 0xF;
                            } else if (status == -5) {
                                D_00245435 = 0x11;
                            } else if (status == -4) {
                                if ((D_00245C5C & 0x200) == 0) {
                                    D_00245435 = 0xC;
                                } else {
                                    D_00245435 = 0x10;
                                }
                            } else if (status == -3) {
                                D_00245435 = 0xE;
                            } else if (status == -2) {
                                D_00245435 = 0xD;
                            } else {
                                D_00245435 = 4;
                                entry->unk0 = 0;
                            }
                        } else {
                            D_00245434 = 4;
                            if (D_00245C60 != 0) {
                                *D_00245C60 = status;
                            }
                        }
                        break;

                    case 3:
                        entry->unk0 = 2;
                        if (status == -4 || status == -5) {
                            D_00245434 = 3;
                            D_00245435 = 0x12;
                        } else if (status == -2) {
                            D_00245434 = 3;
                            D_00245435 = 0xD;
                        } else if (status == 0) {
                            D_00245434 = 4;
                        } else {
                            D_00245434 = 3;
                            D_00245435 = 4;
                            entry->unk0 = 0;
                        }
                        break;

                    case 4:
                        entry->unk0 = 2;
                        if (status < 0) {
                            D_00245434 = 3;
                            if (status == -4 || status == -5) {
                                D_00245435 = 0x12;
                            } else if (status == -2) {
                                D_00245435 = 0xD;
                            } else {
                                D_00245435 = 4;
                                entry->unk0 = 0;
                            }
                        } else {
                            D_00245434 = 4;
                            if (D_00245C70 != 0) {
                                *D_00245C70 = status;
                            }
                        }
                        break;

                    case 5:
                        entry->unk0 = 2;
                        if (status < 0) {
                            D_00245434 = 3;
                            if (status == -5) {
                                D_00245435 = 0x18;
                            } else if (status == -4) {
                                D_00245435 = 0x12;
                            } else if (status == -2) {
                                D_00245435 = 0xD;
                            } else {
                                D_00245435 = 4;
                                entry->unk0 = 0;
                            }
                        } else {
                            if (status == D_0024544C) {
                                D_00245434 = 4;
                            } else {
                                D_00245434 = 3;
                                D_00245435 = 0x16;
                            }
                            if (D_00245450 != 0) {
                                *D_00245450 = status;
                            }
                        }
                        break;

                    case 6:
                        entry->unk0 = 2;
                        if (status < 0) {
                            D_00245434 = 3;
                            if (status == -5) {
                                D_00245435 = 0x19;
                            } else if (status == -4) {
                                D_00245435 = 0x12;
                            } else if (status == -3) {
                                D_00245435 = 0x17;
                            } else if (status == -2) {
                                D_00245435 = 0xD;
                            } else {
                                D_00245435 = 4;
                                entry->unk0 = 0;
                            }
                        } else {
                            if (D_00245450 != 0) {
                                *D_00245450 = status;
                            }
                            if (status == D_0024544C) {
                                D_00245434 = 4;
                                if (D_00245C74 != 0) {
                                    u8 ret_c = memcard_flush(D_00245444);
                                    if (ret_c != 0) {
                                        D_00245434 = 3;
                                        D_00245435 = ret_c;
                                    }
                                }
                            } else {
                                D_00245434 = 3;
                                D_00245435 = 0x16;
                            }
                        }
                        break;

                    case 7:
                        entry->unk0 = 2;
                        if (status == -4 || status == -5) {
                            D_00245434 = 3;
                            D_00245435 = 0x12;
                        } else if (status == -3) {
                            D_00245434 = 3;
                            D_00245435 = 0x17;
                        } else if (status == -2) {
                            D_00245434 = 3;
                            D_00245435 = 0xD;
                        } else if (status == 0) {
                            D_00245434 = 4;
                        } else {
                            D_00245434 = 3;
                            D_00245435 = 4;
                            entry->unk0 = 0;
                        }
                        break;

                    case 8:
                        entry->unk0 = 2;
                        if (status == -4) {
                            D_00245434 = 3;
                            D_00245435 = 0x1A;
                        } else if (status == -2) {
                            D_00245434 = 3;
                            D_00245435 = 0xD;
                        } else if (status == 0) {
                            D_00245434 = 4;
                        } else {
                            D_00245434 = 3;
                            D_00245435 = 4;
                            entry->unk0 = 0;
                        }
                        break;

                    case 9:
                        entry->unk0 = 2;
                        if (status == -4) {
                            D_00245434 = 3;
                            D_00245435 = 0x1B;
                        } else if (status == -2) {
                            D_00245434 = 3;
                            D_00245435 = 0xD;
                        } else if (status == 0) {
                            D_00245434 = 4;
                        } else {
                            D_00245434 = 3;
                            D_00245435 = 4;
                            entry->unk0 = 0;
                        }
                        break;

                    case 10:
                        entry->unk0 = 2;
                        if (status < 1) {
                            if (status == -4 || status == 0) {
                                D_00245434 = 3;
                                D_00245435 = 0x1B;
                            } else if (status == -2) {
                                D_00245434 = 3;
                                D_00245435 = 0xD;
                            } else {
                                D_00245434 = 3;
                                D_00245435 = 4;
                                entry->unk0 = 0;
                            }
                        } else {
                            D_00245434 = 4;
                            if (D_00245C80 != 0) {
                                *D_00245C80 = status;
                            }
                        }
                        break;

                    case 11:
                        entry->unk0 = 2;
                        if (status == -4 || status == 0) {
                            D_00245434 = 3;
                            D_00245435 = 0xC;
                        } else if (status == -2) {
                            D_00245434 = 3;
                            D_00245435 = 0xD;
                        } else if (status == 1) {
                            D_00245434 = 4;
                        } else {
                            D_00245434 = 3;
                            D_00245435 = 4;
                            entry->unk0 = 0;
                        }
                        break;

                    case 12:
                        entry->unk0 = 2;
                        if (status == -4) {
                            D_00245434 = 3;
                            D_00245435 = 0xC;
                        } else if (status == -2) {
                            D_00245434 = 3;
                            D_00245435 = 0xD;
                        } else if (status == 0) {
                            D_00245434 = 4;
                        } else {
                            D_00245434 = 3;
                            D_00245435 = 4;
                            entry->unk0 = 0;
                        }
                        break;

                    case 13:
                        entry->unk0 = 2;
                        if (status == -6) {
                            D_00245434 = 3;
                            D_00245435 = 0x14;
                        } else if (status == -5) {
                            D_00245434 = 3;
                            D_00245435 = 0x13;
                        } else if (status == -4) {
                            D_00245434 = 3;
                            D_00245435 = 0xC;
                        } else if (status == -2) {
                            D_00245434 = 3;
                            D_00245435 = 0xD;
                        } else if (status == 0) {
                            D_00245434 = 4;
                        } else {
                            D_00245434 = 3;
                            D_00245435 = 4;
                            entry->unk0 = 0;
                        }
                        break;

                    case 14:
                        if (status == 0) {
                            D_00245434 = 4;
                        } else {
                            D_00245434 = 3;
                            D_00245435 = 8;
                        }
                        break;

                    case 15:
                        if (status == 0) {
                            D_00245434 = 4;
                        } else {
                            D_00245434 = 3;
                            D_00245435 = 9;
                        }
                        break;

                    case 16:
                        entry->unk0 = 2;
                        if (status < 0) {
                            if (status == -4 || status == 0) {
                                D_00245434 = 3;
                                D_00245435 = 0x1B;
                            } else if (status == -2) {
                                D_00245434 = 3;
                                D_00245435 = 0xD;
                            } else {
                                D_00245434 = 3;
                                D_00245435 = 4;
                                entry->unk0 = 0;
                            }
                        } else {
                            D_00245434 = 4;
                            if (D_00245C84 != 0) {
                                *D_00245C84 = status;
                            }
                        }
                        break;

                    case 17:
                        entry->unk0 = 2;
                        if (status == -4 || status == 1) {
                            D_00245434 = 3;
                            D_00245435 = 0xC;
                        } else if (status == -2) {
                            D_00245434 = 3;
                            D_00245435 = 0xD;
                        } else if (status == 0) {
                            D_00245434 = 4;
                        } else {
                            D_00245434 = 3;
                            D_00245435 = 4;
                            entry->unk0 = 0;
                        }
                        break;
                    }
                } else if (res == -1) {
                    entry->unk0 = 0;
                    entry->unk1 = 0;
                    entry->unkC = 0;
                    entry->unk10 = 0;
                    if (D_00245434 == 2) {
                        D_00245434 = 3;
                        D_00245435 = 10;
                    }
                }
            }
        }

        memcard_dispatch_cmd();

        if (D_00245410 == 0) {
            memcard_start_get_info(D_00245C88[D_00245430].unk4, D_00245C88[D_00245430].unk8);
            D_00245430++;
            if (D_00245430 >= 2) {
                D_00245430 = 0;
            }
        }
    }
}
