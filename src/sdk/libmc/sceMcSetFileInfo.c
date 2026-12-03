/* @orig func_00113478 0x00113478 */
#include "ps2types.h"

/*
 * sceMcSetFileInfo implementation.
 * Validates initialization state, copies file table info / filename,
 * flushes cache, and initiates RPC transfer (cmd 0xe) to memory card server.
 */

extern s32 D_001DC058;
extern s32 D_001FBAA4;
extern u8 D_001FBA80[];
extern u8 D_001FBAC0[];
extern u8 D_001FBB30[];
extern u8 D_001FD040[];

extern void strncpy(u8 *dst, const char *src, s32 maxlen);
extern void FlushCache(s32 type);
extern s32 sceSifCallRpc(void *client, s32 cmd, s32 subcmd, void *sendbuf, s32 sendsize, void *recvbuf, s32 recvsize, s32 flag, s32);

typedef struct {
    u64 data[8];
} McTableEntry;

s32 sceMcSetFileInfo(s32 port, s32 slot, const char *name, const McTableEntry *table, u32 flags) {
    s32 ret = D_001DC058;

    if (ret != 0) {
        return ret;
    }

    if (*(s32 *)&D_001FBA80[0x24] == 0) {
        return -100;
    }

    *(u32 *)&D_001FBB30[0x08] = flags & 7;
    *(s32 *)&D_001FBB30[0x00] = port;
    *(s32 *)&D_001FBB30[0x04] = slot;

    *(McTableEntry *)D_001FBAC0 = *table;

    *(void **)&D_001FBB30[0x10] = D_001FBAC0;
    strncpy(&D_001FBB30[0x14], name, 0x3FF);
    D_001FBB30[0x413] = 0;

    FlushCache(0);

    ret = sceSifCallRpc(D_001FBA80, 0xE, 1, D_001FBB30, 0x414, D_001FD040, 4, 0, 0);
    if (ret == 0) {
        D_001DC058 = 0xE;
    }

    return ret;
}
