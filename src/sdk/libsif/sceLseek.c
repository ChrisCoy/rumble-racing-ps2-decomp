/* @orig func_0010D1E8 0x0010D1E8 */
#include "ps2types.h"

/*
 * func_0010D1E8 (sceLseek)
 * Repositions read/write file offset for an open file descriptor.
 */

extern s32 get_iob(s32 fd);
extern s32 sceFs_lock_stub(s32 arg0);
extern void sceFs_unlock_stub(void);
extern s32 sceSifCallRpc(u32 arg0, s32 arg1, s32 arg2, void *arg3, s32 arg4, void *arg5, s32 arg6, u32 arg7, s32 arg8);

extern s32 D_001DBF7C;
extern s32 D_001DBF80;
extern s32 D_001F8F00[];

s32 sceLseek(s32 fd, s32 offset, s32 whence) {
    s32 *fileDesc;
    s32 res;
    s32 isAsync;
    s32 sema;
    u8 *retBuf;

    fileDesc = (s32 *)get_iob(fd);

    if (D_001DBF7C == 0) {
        return -1;
    }

    if (sceFs_lock_stub(4) != 0) {
        return -16;
    }

    if (fileDesc == NULL || fileDesc[1] == 0) {
        sceFs_unlock_stub();
        return -9;
    }

    D_001F8F00[0] = fileDesc[0];
    D_001F8F00[1] = offset;
    D_001F8F00[2] = whence;

    if (fileDesc[1] & 0x8000) {
        isAsync = 1;
        sema = D_001DBF80;
    } else {
        isAsync = 0;
        sema = -1;
    }

    retBuf = (u8 *)0x001F9B40;

    res = sceSifCallRpc(
        0x001F9D10,
        4,
        isAsync,
        D_001F8F00,
        12,
        retBuf,
        4,
        0x0010CD40,
        sema
    );

    if (res < 0) {
        sceFs_unlock_stub();
        return -1;
    }

    if (fileDesc[1] & 0x8000) {
        return 0;
    }

    sceFs_unlock_stub();
    return *(s32 *)((u32)retBuf | 0x20000000);
}
