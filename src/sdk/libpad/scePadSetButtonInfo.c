/* @orig func_0010F488 0x0010F488 */
#include "ps2types.h"

/* Forward declarations */
s32 scePadSetButtonInfo(s32 port, s32 slot, u32 buttonInfo);
extern s32 sceSifCallRpc(void *param1, s32 param2, s32 param3, void *param4, s32 param5, void *param6, s32 param7, s32 param8, s32);
extern s32 scePadSetReqState(s32 port, s32 slot, s32 state);

/* Global structures / buffers */
extern u8 D_001FA040[];

struct PadButtonInfoCmd {
    s32 cmd;      /* 0x00: 10 */
    s32 port;     /* 0x04 */
    s32 slot;     /* 0x08 */
    u32 info;     /* 0x0c */
    s32 status;   /* 0x10 */
};

extern struct PadButtonInfoCmd D_001FA380;

/**
 * scePadSetButtonInfo (func_0010F488)
 * Sends a button info command buffer to the pad sub-system / RPC,
 * and if successful and status returns 1, calls func_0010ED20.
 */
s32 scePadSetButtonInfo(s32 port, s32 slot, u32 buttonInfo) {
    D_001FA380.cmd = 10;
    D_001FA380.port = port;
    D_001FA380.slot = slot;
    D_001FA380.info = buttonInfo;

    if (sceSifCallRpc(D_001FA040, 1, 0, &D_001FA380, 0x80, &D_001FA380, 0x80, 0, 0) < 0) {
        return 0;
    }

    if (D_001FA380.status == 1) {
        scePadSetReqState(port, slot, 2);
    }

    return D_001FA380.status;
}
