/* @orig func_0010D760 0x0010D760 */
#include "ps2types.h"

/* Forward declarations of unknown callees */
extern void *get_iob(u32 fd); /* func_0010CCF8 */
extern void sceFsInit(void); /* func_0010CD48 */
extern s32 sceSifCallRpc(void *client, s32 rpc_num, s32 mode, void *send_buf, s32 send_size, void *recv_buf, s32 recv_size, void *fend_func, void *fend_para); /* func_0010C5C0 */

/* Known callee prototypes */
extern s32 sceSifCheckStatRpc(void *client); /* func_0010C7B0 */
extern s32 sceFs_lock_stub(void); /* func_0010CD30 */
extern void sceFs_unlock_stub(void); /* func_0010CD38 */

/* Global data references */
extern s32 D_001DBF7C;
extern s32 D_001DBF80;
extern u8 D_001F8F00[];
extern u8 D_001F9B40[];
extern u8 D_001F9D10[];

/**
 * sceIoctl implementation for PS2 R5900.
 * Performs I/O control operations via SIF RPC to the IOP.
 */
s32 sceIoctl(s32 fd, s32 cmd, void *arg) {
    s32 *desc;
    s32 sema_ret;
    s32 mode;
    s32 intr_state;

    mode = 0;
    intr_state = -1;

    desc = (s32 *)get_iob(fd);

    if (D_001DBF7C == 0) {
        sceFsInit();
    }

    if (cmd != 1) {
        if (sceFs_lock_stub() != 0) {
            return -16;
        }
    }

    if (desc == NULL || desc[1] == 0) {
        if (cmd == 1) {
            return -9;
        }
        sceFs_unlock_stub();
        return -9;
    }

    if (cmd == 1) {
        if (sceSifCheckStatRpc(D_001F9D10) != 0) {
            *(s32 *)arg = cmd;
        } else {
            *(s32 *)arg = 0;
        }
        return 0;
    }

    /* cmd != 1: prepare 0x408 byte SIF RPC packet */
    *(s32 *)&D_001F8F00[0] = desc[0];
    *(s32 *)&D_001F8F00[4] = cmd;

    /* Copy 0x400 (1024) bytes from arg into buffer at D_001F8F00 + 8 */
    if (((uintptr_t)arg | (uintptr_t)&D_001F8F00[8]) & 7) {
        u8 *src = (u8 *)arg;
        u8 *dst = &D_001F8F00[8];
        u8 *end = src + 0x400;
        do {
            u64 v1, a3, t0, t2;
            __builtin_memcpy(&v1, src + 0x00, 8);
            __builtin_memcpy(&a3, src + 0x08, 8);
            __builtin_memcpy(&t0, src + 0x10, 8);
            __builtin_memcpy(&t2, src + 0x18, 8);

            __builtin_memcpy(dst + 0x00, &v1, 8);
            __builtin_memcpy(dst + 0x08, &a3, 8);
            __builtin_memcpy(dst + 0x10, &t0, 8);
            __builtin_memcpy(dst + 0x18, &t2, 8);

            src += 0x20;
            dst += 0x20;
        } while (src != end);
    } else {
        u64 *src = (u64 *)arg;
        u64 *dst = (u64 *)&D_001F8F00[8];
        u64 *end = (u64 *)((u8 *)arg + 0x400);
        do {
            u64 v1 = src[0];
            u64 a3 = src[1];
            u64 t0 = src[2];
            u64 t2 = src[3];

            dst[0] = v1;
            dst[1] = a3;
            dst[2] = t0;
            dst[3] = t2;

            src += 4;
            dst += 4;
        } while (src != end);
    }

    if (desc[1] & 0x8000) {
        mode = 1;
        intr_state = D_001DBF80;
    }

    /* Stack argument: intr_state at sp[0] */
    sema_ret = sceSifCallRpc(D_001F9D10, 5, mode, D_001F8F00, 0x408, D_001F9B40, 4, (void *)0x0010CD40, (void *)intr_state);

    if (sema_ret < 0) {
        sceFs_unlock_stub();
        return -1;
    }

    if (desc[1] & 0x8000) {
        return 0;
    }

    /* Wait and release / read return value */
    sceFs_unlock_stub();
    return *(s32 *)D_001F9B40;
}
