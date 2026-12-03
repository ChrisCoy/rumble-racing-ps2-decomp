/* @orig func_0010F850 0x0010F850 */
#include "ps2types.h"

/*
 * Callee func_0010C5C0 is likely sceSifCallRpc or similar SIF RPC function.
 * Original: scePadSetWarningLevel (libpad RPC)
 */
extern s32 sceSifCallRpc(void *client, u32 rpc_id, u32 mode, void *send, s32 ssize, void *receive, s32 rsize, void *ack, s32);

typedef struct {
    u32 cmd;
    s32 level;
    s32 res;
} PadWarningLevelRpc;

extern u8 D_001FA040[];
extern PadWarningLevelRpc D_001FA380;

/*
 * Sets the pad library warning level via SIF RPC.
 * Returns the result stored in the RPC buffer if call succeeded (>= 0), else 0.
 */
s32 scePadSetWarningLevel(s32 level) {
    PadWarningLevelRpc *rpc = &D_001FA380;

    rpc->cmd = 0x14;
    rpc->level = level;

    if (sceSifCallRpc(D_001FA040, 1, 0, rpc, 0x80, rpc, 0x80, 0, 0) >= 0) {
        return rpc->res;
    }
    return 0;
}
