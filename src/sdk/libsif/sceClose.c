/* @orig func_0010D0F0 0x0010D0F0 */
#include "ps2types.h"

/*
 * func_0010D0F0 (sceClose)
 *
 * Closes an open file descriptor/handle via the Sony I/O RPC subsystem.
 */

/* Forward declarations of external callees and data */
extern void *get_iob(s32 fd); /* func_0010CCF8 */
extern s32 sceFs_lock_stub(s32, s32); /* func_0010CD30 */
extern void sceFs_unlock_stub(void); /* func_0010CD38 */
extern s32 sceSifCallRpc(void *, s32, s32, void *, s32, void *, s32, s32, s32); /* func_0010C5C0 */

extern s32 D_001DBF7C;
extern u32 D_001F8F00;
extern u8 D_001F9D10[];
extern u32 D_001F9B40;

s32 sceClose(s32 fd) {
    u32 *fdEntry;
    s32 result;

    fdEntry = (u32 *)get_iob(fd);

    if (D_001DBF7C == 0) {
        return -1;
    }

    if (sceFs_lock_stub(1, 0) != 0) {
        return -16;
    }

    if (fdEntry == NULL || fdEntry[1] == 0) {
        sceFs_unlock_stub();
        return -9;
    }

    D_001F8F00 = fdEntry[0];

    if (sceSifCallRpc(D_001F9D10, 1, 0, &D_001F8F00, 4, &D_001F9B40, 4, 0, 0) < 0) {
        sceFs_unlock_stub();
        return -1;
    }

    fdEntry[1] = 0;
    result = *(volatile s32 *)((u32)&D_001F9B40 | 0x20000000);
    sceFs_unlock_stub();

    return result;
}
