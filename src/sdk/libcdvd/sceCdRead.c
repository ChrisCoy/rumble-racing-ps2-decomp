/* @orig func_001107D8 0x001107D8 */
#include "ps2types.h"

/* Struct representing the parameters passed to the low-level CD read command */
struct CdReadCmd {
    u32 lbn;
    u32 sectors;
    void *buf;
    u8 mode[3];
    u8 pad;
    void *callback_arg;
    void *sync_var;
};

/* External function declarations */
extern s32 SignalSema(s32 sema_id);
extern void sceSifWriteBackDCache(void *buf, s32 size);
extern s32 sceSifCallRpc(u32 cmd, u32 arg1, u32 arg2, void *src, s32 size, s32 arg5, s32 arg6, void *cb, void *dest);
extern s32 sceCd_ncmd_lock_and_bind(s32 mode);
extern s32 sceCdNcmdDiskReady(void);
extern void printf(u32 msg_id);

/* External global variables */
extern s32 D_001DBFE8;
extern s32 D_001DBFF8;
extern s32 D_001DC004;
extern s32 D_001DC038;
extern u8 D_001FA700[];
extern u8 D_001FA780[];
extern struct CdReadCmd D_001FA840;
extern u32 D_001FABC0;

/**
 * func_001107D8 (sceCdRead)
 * Initiates an asynchronous read of sectors from the CD/DVD drive.
 */
s32 sceCdRead(u32 lbn, u32 sectors, void *buf, const u8 *mode) {
    s32 transfer_size;
    s32 status;

    if (sceCdNcmdDiskReady() == 6) {
        return 0;
    }

    if (sceCd_ncmd_lock_and_bind(4) == 0) {
        return 0;
    }

    D_001FA840.lbn = lbn;
    D_001FA840.sectors = sectors;
    D_001FA840.buf = buf;
    D_001FA840.mode[0] = mode[0];
    D_001FA840.mode[1] = mode[1];
    D_001FA840.mode[2] = mode[2];
    D_001FA840.callback_arg = (void *)D_001FA780;
    D_001FA840.sync_var = (void *)&D_001FABC0;

    if (mode[2] == 1) {
        transfer_size = sectors * 0x918;
    } else if (mode[2] < 2) {
        transfer_size = sectors << 11;
    } else if (mode[2] == 2) {
        transfer_size = sectors * 0x924;
    } else {
        transfer_size = sectors << 11;
    }

    D_001FABC0 = 0;

    sceSifWriteBackDCache(buf, transfer_size);
    sceSifWriteBackDCache(D_001FA780, 0x90);
    sceSifWriteBackDCache(&D_001FA840, 0x18);
    sceSifWriteBackDCache(&D_001FABC0, 4);

    if (D_001DBFE8 > 0) {
        printf(0x001E6868);
    }

    D_001DC038 = 1;
    D_001DC004 = 1;

    status = sceSifCallRpc((u32)D_001FA700, 1, 1, &D_001FA840, 0x18, 0, 0, (void *)0x0010FBB8, D_001FA780);
    if (status >= 0) {
        if (D_001DBFE8 > 0) {
            printf(0x001E6858);
        }
        return 1;
    }

    D_001DC038 = 0;
    D_001DC004 = 0;
    SignalSema(D_001DBFF8);

    return 0;
}
