/* @orig func_00112EF0 0x00112EF0 */
#include "ps2types.h"

/*
 * Original name: sceMcGetInfo (0x00112EF0)
 *
 * Initiates an asynchronous memory card info query (cluster size, free clusters, etc.).
 * Checks if a query is already active, sets up request buffers and callback pointers,
 * clears the temporary buffer, and calls the RPC / Sif send function.
 */

extern s32 D_001DC058;
extern s32 D_001FBAA4;
extern u32 D_001FBAA8;
extern u32 D_001FBAAC;
extern u32 D_001FBAB0;
extern u8 D_001FBA80[];
extern u8 D_001FBB00[];
extern u8 D_001FBF80[];
extern u8 D_001FD040[];

extern void mceGetInfoApdx(u8 *ptr); /* func_00112E98 */
extern void sceSifWriteBackDCache(void *buf, s32 size); /* func_0010BCB0 */
extern s32 sceSifCallRpc(void *client, s32 rpc_num, s32 mode, void *send_buf, s32 send_size, void *recv_buf, s32 recv_size, void (*callback)(void), void *arg); /* func_0010C5C0 */

s32 sceMcGetInfo(s32 port, s32 slot, s32 *type, s32 *freeClusters, s32 *totalClusters) {
    s32 result;

    result = D_001DC058;
    if (result != 0) {
        return result;
    }

    if (D_001FBAA4 == 0) {
        return -100;
    }

    *(u32 *)&D_001FBB00[0x04] = port;
    *(u32 *)&D_001FBB00[0x08] = slot;
    *(void **)&D_001FBB00[0x1C] = (void *)D_001FBF80;

    if (type != NULL) {
        *(u32 *)&D_001FBB00[0x14] = 1;
    } else {
        *(u32 *)&D_001FBB00[0x14] = 0;
    }

    if (freeClusters != NULL) {
        *(u32 *)&D_001FBB00[0x10] = 1;
    } else {
        *(u32 *)&D_001FBB00[0x10] = 0;
    }

    if (totalClusters != NULL) {
        *(u32 *)&D_001FBB00[0x0C] = 1;
    } else {
        *(u32 *)&D_001FBB00[0x0C] = 0;
    }

    D_001FBAA8 = (u32)type;
    D_001FBAAC = (u32)freeClusters;
    D_001FBAB0 = (u32)totalClusters;

    sceSifWriteBackDCache(D_001FBF80, 0xC0);

    result = sceSifCallRpc(D_001FBA80, 1, 1, D_001FBB00, 0x30, D_001FD040, 4, mceGetInfoApdx, D_001FBF80);
    if (result == 0) {
        D_001DC058 = 1;
    }

    return result;
}
