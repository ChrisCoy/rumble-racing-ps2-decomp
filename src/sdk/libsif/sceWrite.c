/* @orig func_0010D578 0x0010D578 */
#include "ps2types.h"

/*
 * func_0010D578 (sceWrite)
 * Writes data to a file descriptor / device using the SIF / IOP RPC interface.
 */

/* Target function defined first */
s32 sceWrite(s32 fd, const void *buf, s32 nbyte);

/* Known callees */
extern s32 sceFs_lock_stub(void); /* func_0010CD30 */
extern void sceFs_unlock_stub(void); /* func_0010CD38 */

/* Unknown callees */
extern void sceSifWriteBackDCache(u32 addr, s32 size); /* func_0010BCB0 */
extern s32 sceSifCallRpc(void *pkt, s32 cmd, s32 flag, void *send_buf, s32 send_size, void *recv_buf, s32 recv_size, void *cb, s32 extra); /* func_0010C5C0 */
extern void *get_iob(u32 fd); /* func_0010CCF8 */

/* Globals */
extern s32 D_001DBF7C;
extern s32 D_001DBF80;
extern u8 D_001F8F00[];
extern u8 D_001F9B40[];
extern u8 D_001F9D10[];
extern u8 D_0010CD40[];

s32 sceWrite(s32 fd, const void *buf, s32 nbyte) {
    u32 *desc;
    u32 buf_addr;
    s32 misalign_len;
    s32 is_async;
    s32 extra_arg;
    s32 ret;

    desc = (u32 *)get_iob(fd);

    if (D_001DBF7C == 0) {
        return -1;
    }

    if (sceFs_lock_stub() /* original also loads $a0=3, unused by the stub */ != 0) {
        return -16;
    }

    if (desc == NULL || desc[1] == 0) {
        sceFs_unlock_stub();
        return -9;
    }

    buf_addr = (u32)buf;
    *(s32 *)&D_001F8F00[8] = nbyte;
    *(u32 *)&D_001F8F00[0] = desc[0];

    if ((buf_addr & 0xF) != 0) {
        misalign_len = ((buf_addr >> 4) << 4) - (buf_addr - 16);
    } else {
        misalign_len = 0;
    }

    *(u32 *)&D_001F8F00[4] = buf_addr;

    if (nbyte < misalign_len) {
        misalign_len = nbyte;
    }

    is_async = 0;
    extra_arg = -1;
    if ((desc[1] & 0x8000) != 0) {
        is_async = 1;
        extra_arg = D_001DBF80;
    }

    if ((desc[1] & 0x20000000) == 0) {
        buf_addr |= 0x20000000;
        sceSifWriteBackDCache(buf_addr, nbyte);
    } else {
        buf_addr |= 0x20000000;
    }

    *(s32 *)&D_001F8F00[12] = misalign_len;

    if (misalign_len > 0) {
        s32 i;
        for (i = 0; i < misalign_len; i++) {
            D_001F8F00[16 + i] = ((u8 *)buf_addr)[i];
        }
    }

    ret = sceSifCallRpc(D_001F9D10, 3, is_async, D_001F8F00, 32, D_001F9B40, 4, D_0010CD40, extra_arg);

    if (ret < 0) {
        sceFs_unlock_stub();
        return -1;
    }

    if ((desc[1] & 0x8000) != 0) {
        return 0;
    }

    sceFs_unlock_stub();
    return *(s32 *)((u32)D_001F9B40 | 0x20000000);
}
