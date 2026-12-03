/* @orig func_0010F7E8 0x0010F7E8 */
#include "ps2types.h"

/*
 * scePadGetModVersion
 *
 * Sends a query (command 0x12) via func_0010C5C0 (likely sceSifCallRpc)
 * to retrieve the pad module version, returning the version word at
 * offset 0xC or 0 on failure.
 */

extern s32 sceSifCallRpc(void *client, s32 rpc_num, s32 mode, void *send, s32 ssize, void *receive, s32 rsize, void *end_func, s32);

extern u8 D_001FA040[];
extern u32 D_001FA380[];

s32 scePadGetModVersion(void)
{
    D_001FA380[0] = 0x12;

    if (sceSifCallRpc(&D_001FA040, 1, 0, &D_001FA380, 0x80, &D_001FA380, 0x80, 0, 0) >= 0) {
        return D_001FA380[3];
    }

    return 0;
}
