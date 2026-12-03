/* @orig func_0010F780 0x0010F780 */
#include "ps2types.h"

/*
 * Callee func_0010C5C0 (likely SifCallRpc or similar PS2 IPC call).
 * Takes 8 arguments passed in registers ($a0-$a3, $t0-$t3 / stack in standard MIPS calling convention).
 */
extern s32 sceSifCallRpc(u32 rpc_client, u32 rpc_num, u32 mode, void *send_buf, s32 send_size, void *recv_buf, s32 recv_size, void *async_handler, s32);

/*
 * Global buffers:
 * 0x001F0000 + 0xA040 -> 0x001FA040 (e.g. SifRpcClientData_t structure)
 * 0x001F0000 + 0xA380 -> 0x001FA380 (input/output buffer for the pad call)
 */
extern u32 D_001FA040;
extern u32 D_001FA380[];

/*
 * func_0010F780 (scePadGetSlotMax)
 *
 * Queries the maximum slot number for a given pad port via RPC.
 * Sets command 0xD and the port number in the request buffer, invokes RPC,
 * and returns the maximum slot number from offset 0xC (or 0 on failure).
 */
s32 scePadGetSlotMax(s32 port)
{
    u32 *buf = D_001FA380;

    buf[0] = 0xd;
    buf[1] = (u32)port;

    if (sceSifCallRpc((u32)&D_001FA040, 1, 0, buf, 0x80, buf, 0x80, 0, 0) < 0) {
        return 0;
    }

    return (s32)buf[3];
}
