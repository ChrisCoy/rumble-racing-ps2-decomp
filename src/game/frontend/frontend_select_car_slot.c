/* @orig func_001A55F0 0x001A55F0 */
#include "ps2types.h"

/* Callee declarations */
extern void ui_load_cari_to_slot(s32 slot_src, s32 tracker_idx); /* func_001A58B0 */
extern void frontend_preview_request_car(s32 arg0, u8 arg1, u8 arg2); /* func_001A6960 */

/* Global data references */
extern u8 *D_001F28FC;
extern u8 D_0022889A[];
extern u8 D_0022889C[];
extern u8 D_0022889E[];
extern u8 D_002288A0[];
extern u8 D_002288A1[];
extern u8 D_002288A8[];

/**
 * Updates slot state and dispatches sub-element configurations or records values.
 *
 * @param index Slot index ($s4 / $a0)
 * @param param1 First coordinate/code ($a1)
 * @param param2 Second coordinate/code ($a2)
 */
void frontend_select_car_slot(s32 index, s32 param1, s32 param2) {
    u8 *base = D_001F28FC;

    if (param1 == -1 && param2 == -1) {
        u8 *statusPtr = base + 0x7c8;
        s8 status = (s8)statusPtr[index];

        if (status == 0) {
            D_0022889A[index] = *(base + index + 0x78c);
            D_0022889C[index] = *(base + index + 0x78e);
        } else if (status == -1) {
            D_0022889E[index] = *(base + index + 0x78c);
            D_002288A0[index] = *(base + index + 0x78e);
        } else {
            s8 val = (s8)*statusPtr;
            if (val > 0 && val < 8) {
                D_002288A1[val] = *(base + 0x78c);
                D_002288A8[*statusPtr] = *(base + 0x78e);
            }
        }
    } else if (*(s8 *)(base + index + 0x7c0) == 0) {
        *(base + index + 0x78c) = (u8)param1;
        *(base + index + 0x78e) = (u8)param2;

        u8 val1 = *(base + index + 0x78c);
        u8 prevVal;
        if (val1 == 0) {
            prevVal = 0x23;
        } else {
            prevVal = val1 - 1;
        }

        s32 blockOffset = index * 12;
        *(base + blockOffset + 0x7a9) = prevVal;
        *(base + blockOffset + 0x7ac) = *(base + index + 0x78c);

        u8 currVal = *(base + index + 0x78c);
        u8 nextVal;
        if (currVal != 0x23) {
            nextVal = currVal + 1;
        } else {
            nextVal = 0;
        }
        *(base + blockOffset + 0x7af) = nextVal;
        *(base + blockOffset + 0x7b2) = 0;

        s32 stepVal = index << 2;
        s32 subOffset = 0;
        s32 i;

        for (i = 0; i < 4; i++) {
            *(base + blockOffset + subOffset + 0x7a8) = *(base + index + 0x78e);
            if (base[6] != 0) {
                *(base + blockOffset + subOffset + 0x7aa) = (u8)stepVal;
            }

            u8 a0_idx = *(base + blockOffset + subOffset + 0x7a9);
            u8 v1_idx = *(base + blockOffset + subOffset + 0x7a8);
            u8 a1_idx = *(base + blockOffset + subOffset + 0x7aa);

            s32 elemOffset = (a0_idx * 18) + (v1_idx * 6);
            s16 param = *(s16 *)(base + elemOffset + 0x4a6);

            ui_load_cari_to_slot(param, a1_idx);

            subOffset += 3;
            stepVal += 1;
        }

        frontend_preview_request_car(index, *(base + index + 0x78c), *(base + index + 0x78e));
    }
}
