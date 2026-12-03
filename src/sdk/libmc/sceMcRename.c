/* @orig func_001135D0 0x001135D0 */
#include "ps2types.h"

/* Extern declarations for unknown callees */
extern void strncpy(void *dst, const char *src, u32 maxlen);
extern s32 FlushCache(s32 mode);
extern s32 sceSifCallRpc(void *client, s32 cmd, s32 priority, void *sendbuf, s32 sendsize, void *recvbuf, s32 recvsize, s32 flag, s32);

/* Global variables */
extern s32 D_001DC058;
extern u8 D_001FBA80[];
extern u8 D_001FBB30[];
extern u8 D_001FBAE0[];
extern u8 D_001FBAC0[];
extern u8 D_001FD040[];

/**
 * sceMcRename - Asynchronously rename a file or directory on a memory card.
 *
 * Checks if a memory card operation is already in progress (D_001DC058 != 0),
 * validates the client state, packs the request buffer with port, slot,
 * command code, and source/target names, flushes cache, and transmits the RPC.
 */
s32 sceMcRename(s32 port, s32 slot, const char *oldpath, const char *newpath)
{
    s32 status = D_001DC058;

    if (status == 0) {
        status = -100;
        if (*(s32 *)&D_001FBA80[0x24] != 0) {
            *(s32 *)&D_001FBB30[0] = port;
            *(s32 *)&D_001FBB30[4] = slot;
            *(s32 *)&D_001FBB30[8] = 0x10;

            strncpy(&D_001FBB30[0x14], oldpath, 0x3FF);
            D_001FBB30[0x413] = 0;

            strncpy(D_001FBAE0, newpath, 0x20);
            *(void **)&D_001FBB30[0x10] = D_001FBAC0;
            D_001FBAC0[0x3F] = 0;

            FlushCache(0);

            status = sceSifCallRpc(D_001FBA80, 0xE, 1, D_001FBB30, 0x414, D_001FD040, 4, 0, 0);
            if (status == 0) {
                D_001DC058 = 0x13;
            }
        }
    }

    return status;
}
