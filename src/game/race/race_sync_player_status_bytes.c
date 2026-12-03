/* @orig func_0017AA70 0x0017AA70 */
#include "ps2types.h"

// External globals & structs
extern void *D_00000AD0;
extern s32 D_00000AE0;
extern void *D_00000BB0[];
extern u8 D_0022871A;
extern u8 D_0022887A[];

/*
 * func_0017AA70: Updates state/bitfield arrays for active entities up to count D_00000AE0.
 * Depending on the threshold flag D_0022871A and entity settings, updates either
 * a single status byte D_0022887A[0] or an indexed byte D_0022887A[id + 1].
 */
void race_sync_player_status_bytes(void) {
    s32 i;
    void **entry_ptr = D_00000BB0;

    for (i = 0; i < D_00000AE0; i++, entry_ptr++) {
        u8 *entry = (u8 *)*entry_ptr;
        if (entry != NULL) {
            if (D_0022871A < 2) {
                if (*(s32 *)((u8 *)D_00000AD0 + 0x2c) == 0) {
                    u8 *sub = *(u8 **)(entry + 0x158);
                    D_0022887A[0] = (D_0022887A[0] & 0xf0) | sub[1];
                } else {
                    u8 val = D_0022887A[0];
                    s32 hi = (s32)val >> 4;
                    if (hi == 0) {
                        u8 *sub = *(u8 **)(entry + 0x158);
                        if (sub[1] != val) {
                            D_0022887A[0] = val | (u8)((sub[1] + 1) << 4);
                        }
                    } else {
                        u8 *sub = *(u8 **)(entry + 0x158);
                        if (sub[1] != (u8)((s32)(val - 1) >> 4)) {
                            D_0022887A[0] = (val & 0xf) | (u8)(((s8)sub[1] + 1) << 4);
                        }
                    }
                }
            } else {
                u8 *sub = *(u8 **)(entry + 0x158);
                u8 *dest = &D_0022887A[sub[0] + 1];

                if (*(s32 *)((u8 *)D_00000AD0 + 0x2c) == 0) {
                    *dest = (*dest & 0xf0) | sub[1];
                } else {
                    u8 val = *dest;
                    s32 hi = (s32)val >> 4;
                    if (hi == 0) {
                        if (sub[1] != val) {
                            *dest = val | (u8)((sub[1] + 1) << 4);
                        }
                    } else {
                        if (sub[1] != (u8)((s32)(val - 1) >> 4)) {
                            *dest = (val & 0xf) | (u8)(((s8)sub[1] + 1) << 4);
                        }
                    }
                }
            }
        }
    }
}
