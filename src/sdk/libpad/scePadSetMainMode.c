/* @orig func_0010F188 0x0010F188 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 sceSifCallRpc(void *param1, s32 param2, s32 param3, void *param4, s32 param5, void *param6, s32 param7, s32 param8, s32);
extern void scePadSetReqState(s32 port, s32 slot, s32 param3);

/*
 * Global buffer / structure at 0x001FA380 and context pointer at 0x001FA040
 */
struct PadCommandContext {
    s32 cmd;      /* 0x00: 6 */
    s32 port;     /* 0x04 */
    s32 slot;     /* 0x08 */
    s32 mode;     /* 0x0C */
    s32 lock;     /* 0x10 */
    s32 result;   /* 0x14 */
};

extern struct PadCommandContext D_001FA380;
extern u8 D_001FA040[];

/*
 * scePadSetMainMode (0x0010F188)
 * Sets main mode (digital / analog) and lock state for the controller.
 */
s32 scePadSetMainMode(s32 port, s32 slot, s32 mode, s32 lock) {
    struct PadCommandContext *ctx = &D_001FA380;

    ctx->cmd = 6;
    ctx->port = port;
    ctx->slot = slot;
    ctx->mode = mode;
    ctx->lock = lock;

    if (sceSifCallRpc(D_001FA040, 1, 0, ctx, 0x80, ctx, 0x80, 0, 0) < 0) {
        return 0;
    }

    if (ctx->result == 1) {
        scePadSetReqState(port, slot, 2);
    }

    return ctx->result;
}
