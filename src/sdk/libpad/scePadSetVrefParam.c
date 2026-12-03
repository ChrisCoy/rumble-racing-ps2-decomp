/* @orig func_0010F648 0x0010F648 */
#include "ps2types.h"

/*
 * scePadSetVrefParam (0x0010F648)
 * Sets vibration / actuator reference parameters for the specified pad port and slot.
 */

extern s32 sceSifCallRpc(void *cmd_ctx, s32 cmd, s32 sub_cmd, void *req, s32 req_size, void *res, s32 res_size, s32 flags, s32);
extern void scePadSetReqState(s32 port, s32 slot, s32 state);

extern u8 D_001FA040[];
extern u8 D_001FA380[];

s32 scePadSetVrefParam(s32 port, s32 slot, const u8 *vref_data) {
    u8 *buf = D_001FA380;
    s32 res;

    *(u32 *)&buf[0x00] = 0xB;
    *(s32 *)&buf[0x04] = port;
    *(s32 *)&buf[0x08] = slot;

    /* Copy 12 bytes of vref_data into buffer at offset 0x0C */
    *(u64 *)&buf[0x0C] = *(const u64 *)&vref_data[0];
    *(u32 *)&buf[0x14] = *(const u32 *)&vref_data[8];

    res = sceSifCallRpc(D_001FA040, 1, 0, buf, 0x80, buf, 0x80, 0, 0);
    if (res < 0) {
        return 0;
    }

    if (*(s32 *)&buf[0x1C] == 1) {
        scePadSetReqState(port, slot, 2);
    }

    return *(s32 *)&buf[0x1C];
}
