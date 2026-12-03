/* @orig func_0010CF30 0x0010CF30 */
#include "ps2types.h"

/*
 * func_0010CF30 (sceOpen)
 *
 * Opens a file with given flags and optional mode/extra argument.
 * Initialises internal state if not done, checks locks/initialisation,
 * copies the filename into an internal buffer (up to 1023 chars + null terminator),
 * passes the request to the low-level RPC/subsystem via func_0010C5C0,
 * and updates/returns the file descriptor slot index.
 */

extern s32 D_001DBF7C;
extern u8 D_001F8F00[];
extern u8 D_001F9B40[];
extern u8 D_001F9D10[];
extern u8 D_001F9C10[];

extern s32 sceFsInit(void);
extern s32 sceFs_check_iop_ver(void);
extern s32 sceFs_lock_stub(void);
extern void sceFs_unlock_stub(void);
extern s32 new_iob(void);
extern s32 sceSifCallRpc(void *a0, s32 a1, s32 a2, void *a3, s32 t0, void *t1, s32 t2, s32 t3, s32);

s32 sceOpen(const char *filename, s32 flag, s32 mode) {
    s32 *slot;
    s32 len;
    s32 ret;
    s32 fd;
    u8 *buf;

    if (D_001DBF7C == 0) {
        sceFsInit();
    }

    if (sceFs_check_iop_ver() != 0) {
        return -0x10004;
    }

    if (sceFs_lock_stub() != 0) {
        return -0x10;
    }

    slot = (s32 *)new_iob();
    if (slot == NULL) {
        sceFs_unlock_stub();
        return -0x13;
    }

    buf = D_001F8F00;
    buf[8] = filename[0];
    len = 0;
    if (filename[0] != '\0') {
        len = 1;
        while (len < 0x400) {
            buf[8 + len] = filename[len];
            if (filename[len] == '\0') {
                break;
            }
            len++;
        }
    }

    if (len == 0x400) {
        buf[8 + 0x3ff] = '\0';
        len = 0x3ff;
    }

    /* Extra parameter passed in $a2 (mode) */
    *(s32 *)(buf + 4) = mode;
    *(s32 *)buf = flag & 0x0fffffff;

    ret = sceSifCallRpc(D_001F9D10, 0, 0, buf, len + 9, D_001F9B40, 4, 0, 0);
    if (ret < 0) {
        sceFs_unlock_stub();
        return -1;
    }

    fd = *(s32 *)((u8 *)D_001F9B40 + ret);
    sceFs_unlock_stub();

    if (fd < 0) {
        slot[1] = 0;
        return fd;
    }

    slot[0] = fd;
    slot[1] |= flag;
    return ((s32)slot - (s32)D_001F9C10) >> 4;
}
