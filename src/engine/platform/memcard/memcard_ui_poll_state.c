/* @orig func_0018C9B0 0x0018C9B0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void memcard_request_rescan(void);
extern s32 memcard_prepare_save_dir(void);
extern void memcard_apply_loaded_save(void);
extern void memcard_poll(void);
extern void memcard_get_dir(s32, s32, void *, s32, s32, void *, void *);
extern s32 memcard_get_rescan_state(void);
extern void *memcard_get_slot_info(s32, s32);

/*
 * Global variables at original addresses
 */
extern void *D_001F28FC; /* gp relative pointer context */
extern u8 D_001E8A60[];
extern u8 D_00228640[];
extern u8 D_0022ACC0[];
extern u8 D_0022AC7D;
extern u8 D_0022AC7E;
extern s32 D_0022AC80;
extern u32 D_0022B1C0;
extern s32 D_0022B1C4;
extern s32 D_0022B1C8;
extern s8 D_0022B1CC;
extern u8 D_0022B1D8;
extern s8 D_0022B1D9;
extern s8 D_0022B1DA;
extern s8 D_0022B1DB;

struct ContextData {
    u8 pad0[0x994];
    struct SubData *sub;
};

struct SubData {
    u8 pad0[1];
    u8 status;
    u8 pad2[0xe];
    s32 flag;
};

/*
 * func_0018C9B0
 * Updates controller / peripheral state and handles state transitions.
 */
s32 memcard_ui_poll_state(void) {
    struct ContextData *ctx;
    s32 state = 0;
    s32 prev_state;

    memcard_poll();
    ctx = (struct ContextData *)D_001F28FC;

    if (D_0022AC80 < 0) {
        if (D_0022AC80 == -1) {
            if (D_0022AC7E != 0) {
                D_0022AC7E--;
            }
            memcard_request_rescan();
            D_0022AC80 = -3;
        } else if (D_0022AC80 < -1) {
            D_0022AC80 = -1 - memcard_get_rescan_state();
            if (D_0022AC80 == -1) {
                ctx->sub = (struct SubData *)memcard_get_slot_info(0, 0);
                if (ctx->sub->status == 2) {
                    D_0022AC80 = 0;
                }
            }
        }
        D_0022B1C4 = -1;
        D_0022B1CC = 0;
        D_0022B1D9 = 0;
    } else {
        if (D_0022AC7E != 0) {
            D_0022AC7E--;
        }
        ctx->sub = (struct SubData *)memcard_get_slot_info(D_0022AC80, 0);
        if (ctx->sub->status != 2) {
            state = -1;
            D_0022AC80 = -1;
        } else if (ctx->sub->flag == 0) {
            state = 1;
        } else if (D_0022B1C4 == -1) {
            state = 2;
        } else if (D_0022B1D9 == 2) {
            state = 4;
        } else if (D_0022B1D9 == 1) {
            state = 3;
        } else {
            state = 0;
        }

        if (state != D_0022B1C4) {
            D_0022B1C8 = D_0022B1C4;
            D_0022B1C4 = state;

            switch (state) {
            case 0:
                if (D_0022B1CC == -2) {
                    D_0022B1CC = 1;
                    D_0022B1D8 = 0xFF;
                    if (memcard_prepare_save_dir() != 0) {
                        D_0022B1D9 = 2;
                    } else {
                        D_0022B1D9 = -3;
                    }
                } else if (D_0022B1CC == 0) {
                    u32 *p = (u32 *)D_00228640;
                    s32 i;
                    D_0022B1C0 = 0;
                    for (i = 0; i < 0x14; i += 2) {
                        *(u32 *)((u8 *)p + 0x2690) = 0;
                        *(u32 *)((u8 *)p + 0x26D0) = 0;
                        p = (u32 *)((u8 *)p + 0x80);
                    }
                    D_0022B1CC = 1;
                    D_0022B1D9 = -1;
                    memcard_get_dir(D_0022AC80, 0, D_001E8A60, 0, 0x14, D_0022ACC0, &D_0022B1C0);
                    memcard_request_rescan();
                } else if (D_0022B1C8 == 2) {
                    D_0022B1CC = 0;
                    break;
                }

                if (D_0022B1C8 == 4) {
                    if (D_0022B1D9 != -3) {
                        if (D_0022B1D9 == 2) {
                            D_0022B1D8 = 1;
                        }
                        D_0022B1D9 = -5;
                    }
                } else if (D_0022B1C8 == 3) {
                    if (D_0022B1D9 != -4) {
                        D_0022B1D9 = -6;
                        memcard_apply_loaded_save();
                    }
                }
                break;

            case 1:
                D_0022B1CC = -1;
                D_0022AC7D = 0;
                break;

            case 2:
                D_0022B1D9 = 0;
                D_0022B1CC = 0;
                break;

            case 3:
            case 4:
            case 5:
                break;

            default:
                if (D_0022B1CC == -2) {
                    D_0022B1D9 = -10;
                } else if (D_0022B1D9 == 2) {
                    D_0022B1D9 = -3;
                } else if (D_0022B1D9 == 1) {
                    D_0022B1D9 = -4;
                }
                D_0022B1CC = 0;
                break;
            }
        }
    }

    if (D_0022B1D9 != D_0022B1DA) {
        D_0022B1DB = D_0022B1DA;
        D_0022B1DA = D_0022B1D9;
    }
    return state;
}
