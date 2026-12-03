/* @orig func_0010D3D0 0x0010D3D0 */
#include "ps2types.h"

/*
 * Target: func_0010D3D0 (sceRead)
 * Reads data from a file descriptor / I/O stream, handling cache invalidation / flushing
 * and submitting an I/O request packet via func_0010C5C0.
 */

/* Callee declarations */
extern s32 sceFs_lock_stub(s32, ...); /* func_0010CD30 */
extern void sceFs_unlock_stub(void); /* func_0010CD38 */
extern void *get_iob(u32 fd); /* func_0010CCF8 */
extern void sceSifWriteBackDCache(void *, u32); /* func_0010BCB0 */
extern s32 sceSifCallRpc(void *, s32, s32, void *, s32, void *, s32, void *, void *); /* func_0010C5C0 */

/* Global variables */
extern s32 D_001DBF7C;
extern s32 D_001DBF80;
extern u8 D_001F8F00[];
extern u8 D_001F9B40[];
extern u8 D_001F9B80[];
extern u8 D_001F9D10[];
extern u8 D_001F9D40[];

s32 sceRead(s32 fd, void *buf, s32 nbytes) {
    s32 *fdInfo;
    s32 isAsync;


    isAsync = 0;
    fdInfo = (s32 *)get_iob(fd);

    if (D_001DBF7C == 0) {
        return -1;
    }

    if (sceFs_lock_stub(2, fdInfo[1]) != 0) {
        return -16;
    }

    if (fdInfo == NULL || fdInfo[1] == 0) {
        sceFs_unlock_stub();
        return -9;
    }

    *(s32 *)&D_001F9D40[4] = -1;
    *(void **)&D_001F9D40[0] = D_001F9B80;
    *(s32 *)&D_001F8F00[0] = fdInfo[0];
    *(void **)&D_001F8F00[4] = buf;
    *(s32 *)&D_001F8F00[8] = nbytes;
    *(void **)&D_001F8F00[12] = D_001F9B80;

    if (fdInfo[1] & 0x8000) {
        isAsync = 1;
        *(s32 *)&D_001F9D40[4] = D_001DBF80;
    }

    if ((fdInfo[1] & 0x20000000) == 0) {
        sceSifWriteBackDCache(buf, nbytes);
    }

    sceSifWriteBackDCache(D_001F9B80, 0x90);
    sceSifWriteBackDCache(D_001F8F00, 0x10);

    if (sceSifCallRpc(D_001F9D10, 2, isAsync, D_001F8F00, 0x10, D_001F9B40, 4, (void *)0x0010D338, D_001F9D40) < 0) {
        sceFs_unlock_stub();
        return -1;
    }

    if ((fdInfo[1] & 0x8000) != 0) {
        return 0;
    }

    sceFs_unlock_stub();
    return *(s32 *)((u32)D_001F9B40 | 0x20000000);
}
