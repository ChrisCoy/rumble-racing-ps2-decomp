/* @orig func_0010F2F8 0x0010F2F8 */
#include "ps2types.h"

/*
 * scePadSetActAlign - Configures actuator alignment data for a controller port/slot.
 *
 * Populates a 0x80-byte request/response buffer at D_001FA380 with command ID 8,
 * port, slot, and 6 actuator alignment bytes from actAlignData. Sends the command via
 * func_0010C5C0, and on success (if status is 1), calls func_0010ED20.
 */

struct PadActAlignRequest {
    s32 cmd;        /* 0x00: command code (8) */
    s32 port;       /* 0x04: controller port */
    s32 slot;       /* 0x08: controller slot */
    u8  data[6];    /* 0x0C: actuator mapping/alignment bytes */
    u8  pad[2];     /* 0x12: padding */
    s32 status;     /* 0x14: result/status code */
    u8  extra[104]; /* 0x18: remainder of 0x80 buffer */
};

extern struct PadActAlignRequest D_001FA380;
extern u8 D_001FA040[];

extern s32 sceSifCallRpc(void *buf, s32 a1, s32 a2, void *cmd_buf, s32 cmd_len, void *reply_buf, s32 reply_len, s32 a7, s32);
extern s32 scePadSetReqState(s32 port, s32 slot, s32 state);

s32 scePadSetActAlign(s32 port, s32 slot, const u8 *actAlignData) {
    s32 i;
    s32 ret;

    D_001FA380.cmd = 8;
    D_001FA380.port = port;
    D_001FA380.slot = slot;

    for (i = 0; i < 6; i++) {
        D_001FA380.data[i] = actAlignData[i];
    }

    ret = sceSifCallRpc(D_001FA040, 1, 0, &D_001FA380, 0x80, &D_001FA380, 0x80, 0, 0);
    if (ret < 0) {
        return 0;
    }

    ret = D_001FA380.status;
    if (ret == 1) {
        scePadSetReqState(port, slot, 2);
        ret = D_001FA380.status;
    }

    return ret;
}
