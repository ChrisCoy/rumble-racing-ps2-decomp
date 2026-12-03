/* @orig func_001C80A0 0x001C80A0 */
#include "ps2types.h"

/* Extern declarations */
extern void pad_get_analog_data(s32 index);
extern void replay_finalize_streams(void);

extern u8 *D_001F4D30;
extern u32 *D_001F22A0[];
extern u32 D_001F2800[];

/*
 * func_001C80A0:
 * Processes active entity input/state masks and updates state ring/packet buffers.
 * Iterates through active slots, computes button/flag masks, checks against current
 * buffer headers, and either increments the repeat count or writes a new state entry.
 * Finally, appends or increments a parameter entry in the auxiliary buffer.
 */
void replay_record_inputs(u32 param_1) {
    s32 i;
    u8 *buf;
    u8 *pAux;
    u32 *pMasks;
    u32 **ppObj;

    if (D_001F4D30 == NULL || D_001F4D30[2] != 0) {
        return;
    }

    ppObj = D_001F22A0;
    pMasks = D_001F2800;

    for (i = 0; i < (s8)D_001F4D30[0]; i++) {
        u32 *obj = *ppObj;

        if (obj[0x10C / 4] == 0) {
            u8 *stateObj = (u8 *)obj[0x158 / 4];
            u32 flags = *(u32 *)(stateObj + 0xC);
            u16 mask = 0;

            if (flags & pMasks[1])  mask |= 0x001;
            if (flags & pMasks[2])  mask |= 0x002;
            if (flags & pMasks[3])  mask |= 0x004;
            if (flags & pMasks[4])  mask |= 0x008;
            if (flags & pMasks[5])  mask |= 0x010;
            if (flags & pMasks[6])  mask |= 0x020;
            if (flags & pMasks[7])  mask |= 0x040;
            if (flags & pMasks[8])  mask |= 0x080;
            if (flags & 0x1000)     mask |= 0x100;
            if (flags & 0x4000)     mask |= 0x200;
            if (flags & pMasks[9])  mask |= 0x400;
            if (flags & pMasks[10]) mask |= 0x800;

            pad_get_analog_data(i);

            buf = *(u8 **)(D_001F4D30 + i * 4 + 0x18);
            if (mask == *(u16 *)(buf + 4)) {
                u8 b3 = stateObj[3];
                u32 t0 = b3 & 1;
                u32 t1 = b3 & 2;

                if ((t0 != 0 || (buf[2] & 0x80) == 0) &&
                    (t1 != 0 || (buf[3] & 0x80) == 0) &&
                    (t0 == 0 || ((buf[2] & 0x80) != 0 && buf[1] == stateObj[4] && (buf[2] & 0x7F) == stateObj[5])) &&
                    (t1 == 0 || ((buf[3] & 0x80) != 0 && (buf[3] & 0x7F) == stateObj[7])) &&
                    buf[0] != 0xFF) {
                    buf[0]++;
                    goto next_slot;
                }
            }

            if ((u32)(buf - *(u8 **)(D_001F4D30 + i * 4 + 0x10)) / 6 < 0x9FFE) {
                buf[6] = 1;
                if ((stateObj[3] & 1) == 0) {
                    buf[7] = 0x80;
                    buf[8] = 0x40;
                } else {
                    buf[7] = stateObj[4];
                    buf[8] = (stateObj[5] & 0x7F) | 0x80;
                }

                if ((stateObj[3] & 2) == 0) {
                    buf[9] = 0x40;
                } else {
                    buf[9] = (stateObj[7] & 0x7F) | 0x80;
                }

                *(u16 *)(buf + 10) = mask;
                *(u8 **)(D_001F4D30 + i * 4 + 0x18) = buf + 6;
            } else {
                D_001F4D30[2] = 1;
                replay_finalize_streams();
            }
        }

next_slot:
        ppObj++;
        pMasks = (u32 *)((u8 *)pMasks + 0x34);
    }

    pAux = *(u8 **)(D_001F4D30 + 0x24);
    if (param_1 == (u32)(pAux[2] | ((pAux[1] & 0x0F) << 8))) {
        u32 count = (u32)(pAux[0] | ((pAux[1] & 0xF0) << 4));
        if (count != 0xFFF) {
            count++;
            pAux[0] = (u8)count;
            pAux[1] = (pAux[1] & 0x0F) | (u8)((count >> 4) & 0xF0);
            return;
        }
    }

    if ((u32)(pAux - *(u8 **)(D_001F4D30 + 0x20)) / 3 < 0x27FE) {
        pAux[3] = 1;
        pAux[4] = (pAux[4] & 0x0F) | (u8)((param_1 >> 8) & 0x0F);
        pAux[5] = (u8)param_1;
        *(u8 **)(D_001F4D30 + 0x24) = pAux + 3;
    } else {
        D_001F4D30[2] = 1;
        replay_finalize_streams();
    }
}
