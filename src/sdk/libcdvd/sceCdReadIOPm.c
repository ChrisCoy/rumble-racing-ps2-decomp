/* @orig func_001109A0 0x001109A0 */
#include "ps2types.h"

/* Extern declarations for unknown callees */
extern s32 sceCdNcmdDiskReady(void); /* func_00110428 */
extern s32 sceCd_ncmd_lock_and_bind(s32); /* func_001102B8 */
extern void sceSifWriteBackDCache(void *, u32); /* func_0010BCB0 */
extern s32 sceSifCallRpc(void *, u32, u32, void *, u32, u32, u32, void *, void *); /* func_0010C5C0 */
extern s32 SignalSema(s32); /* func_001093C0 */
extern void printf(void *); /* func_0011A8C8 */

/* Extern declarations for global variables / buffers */
extern u8 D_001FA840[];
extern u8 D_001FA780[];
extern u8 D_001FABC0[];
extern u8 D_001FA700[];
extern void cd_callback(s32 *arg0); /* used only as RPC callback address */
extern u8 D_001E6858[];
extern s32 D_001DC038;
extern s32 D_001DC004;
extern s32 D_001DBFE8;
extern s32 D_001DBFF8;

struct CdReadIOPmArgs {
    u32 lsn;
    u32 sectors;
    void *buf;
    u8 mode[3];
    u8 pad[1];
    void *cb;
    void *cb_arg;
};

/*
 * func_001109A0 (sceCdReadIOPm)
 * Initiates an asynchronous CD/DVD read operation to IOP memory.
 */
s32 sceCdReadIOPm(u32 lsn, u32 sectors, void *buf, const u8 *mode) {
    struct CdReadIOPmArgs *args;

    if (sceCdNcmdDiskReady() == 6) {
        return 0;
    }

    if (!sceCd_ncmd_lock_and_bind(5)) {
        return 0;
    }

    args = (struct CdReadIOPmArgs *)D_001FA840;
    args->lsn = lsn;
    args->sectors = sectors;
    args->buf = buf;
    args->mode[0] = mode[0];
    args->mode[1] = mode[1];
    args->mode[2] = mode[2];
    args->cb = D_001FA780;
    args->cb_arg = D_001FABC0;

    sceSifWriteBackDCache(args, 0x18);

    D_001DC038 = 1;
    D_001DC004 = 1;

    if (sceSifCallRpc(D_001FA700, 0xd, 1, args, 0x18, 0, 0, (void *)cd_callback, &D_001DC038) >= 0) {
        if (D_001DBFE8 > 0) {
            printf(D_001E6858);
        }
        return 1;
    }

    D_001DC038 = 0;
    D_001DC004 = 0;
    SignalSema(D_001DBFF8);

    return 0;
}
