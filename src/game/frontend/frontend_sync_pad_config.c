/* @orig func_001A5340 0x001A5340 */
#include "ps2types.h"

/*
 * func_001A5340:
 * Handles state updates and data transfers for game controllers / race participants.
 * When param_1 == -1, polls status for two slots and updates internal flags/counters.
 * Otherwise, copies a 0x34-byte (13 words) struct based on param_3/lookup tables
 * and invokes func_00123430.
 */

extern s32 pad_get_type(s32 arg0);
extern void pad_set_vibration_enabled(s32 arg0, u8 arg1);

extern u8 D_00228640;
extern u8 D_0022A044[];
extern u8 D_0022A046[];
extern u8 D_0022A042[]; /* 0x228640 + 0x1A02 */
extern u8 D_001F21BE;   /* gp - 0x5de0 / gp offset matching gp-relative addressing */
extern s32 *D_001F21C0;
extern u32 D_001EB910[];
extern u32 D_001F2800[];

void frontend_sync_pad_config(s32 param_1, s32 param_2, s32 param_3) {
    if (D_00228640 != 0) {
        if (param_1 == -1) {
            s32 i;
            u8 *base = (u8 *)0x00228640;

            for (i = 0; i < 2; i++) {
                s32 status = pad_get_type(i);
                s8 new_val;

                if (status == 4) {
                    new_val = 1;
                } else if (status == 3) {
                    new_val = 0;
                } else if (status == 2) {
                    new_val = 2;
                } else {
                    new_val = 0;
                }

                s8 cur_val = *(s8 *)(base + 0x1A02 + i);
                if (cur_val != new_val) {
                    *(s8 *)(base + 0x1A02 + i) = new_val;
                    if (*(u8 *)(base + 0x1A04 + i) >= 3) {
                        *(u8 *)(base + 0x1A04 + i) = 0;
                    }
                }
            }
        } else {
            u32 index;
            if (param_3 == -1) {
                index = D_0022A044[param_1];
            } else {
                index = param_3;
            }

            u32 *src = (u32 *)((u8 *)D_001EB910 + index * 52);
            u32 *dst = (u32 *)((u8 *)D_001F2800 + param_1 * 52);

            s32 i;
            for (i = 0; i < 13; i++) {
                dst[i] = src[i];
            }

            if (D_001F21BE == 0 && D_001F21C0 != 0 && D_001F21C0[11] != 0) {
                pad_set_vibration_enabled(param_1, 0);
            } else {
                pad_set_vibration_enabled(param_1, D_0022A046[param_1]);
            }
        }
    }
}
