/* @orig func_001C8520 0x001C8520 */
#include "ps2types.h"

/*
 * Global variables accessed via $gp:
 * 0x3640($gp) -> D_001F4D30
 * 0x0AD0($gp) -> D_001F21C0
 */
extern u8 *D_001F4D30;
extern u8 *D_001F21C0;

/*
 * func_001C8520
 *
 * Initializes or updates buffer pointers and headers based on the state in
 * D_001F21C0 and D_001F4D30.
 */
u32 replay_init_buffers(u32 param_1) {
    u8 *buf = D_001F4D30;
    u8 *state = D_001F21C0;
    s32 count;

    if (buf == NULL || (count = *(s32 *)(state + 8)) == 0) {
        *(u32 *)(state + 0x2c) = 0;
    } else {
        buf[2] = 0;
        count = *(s32 *)(state + 8);

        if (*(s32 *)(state + 0x2c) == 0) {
            u8 *ptr = buf + 0x28;
            s32 i;

            buf[0] = (u8)count;
            *(u32 *)(buf + 4) = param_1;

            for (i = 0; i < count; i++) {
                *(u8 **)(buf + 0x10 + i * 4) = ptr;
                *(u8 **)(buf + 0x18 + i * 4) = ptr;
                ptr += 0x3c000;
                **(u8 **)(buf + 0x10 + i * 4) = 0xff;
            }

            *(u8 **)(buf + 0x20) = ptr;
            *(u8 **)(buf + 0x24) = ptr;

            **(u8 **)(buf + 0x20) = 0xff;
            (*(u8 **)(buf + 0x20))[1] = ((*(u8 **)(buf + 0x20))[1] & 0x0f) | 0xf0;
        } else {
            u8 *ptr = buf + 0x28;
            s32 i;

            for (i = 0; i < count; i++) {
                *(u8 **)(buf + 0x10 + i * 4) = ptr;
                *(u8 **)(buf + 0x18 + i * 4) = ptr;
                ptr += 0x3c000;
                *(u8 **)(buf + 0x18 + i * 4) += 6;
                *(u16 *)(buf + 8 + i * 2) = (u16)(**(u8 **)(buf + 0x18 + i * 4));
            }

            *(u8 **)(buf + 0x20) = ptr;
            *(u8 **)(buf + 0x24) = ptr;

            *(u8 **)(buf + 0x24) += 3;
            {
                u8 *p = *(u8 **)(buf + 0x24);
                u32 val = (u32)p[0] | ((u32)(p[1] & 0xf0) << 4);
                *(u32 *)(buf + 0x0c) = val & 0xffff;
            }

            param_1 = *(u32 *)(buf + 4);
        }
    }

    return param_1;
}
