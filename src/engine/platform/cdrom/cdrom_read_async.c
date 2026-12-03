#include "ps2types.h"

extern s32 sceCdRead(s32 lsn, s32 sectors, u32 dst_addr, void *rmode);
extern void sceCdGetError(void);

extern s32 D_001EEFA4;    /* CD read-in-progress flag */
extern s32 D_001EEFB0[];  /* 4 x 0x24-byte CD file slots (lsn at +0x00) */
extern s32 D_001E9760;    /* max retry count */
extern u8  D_001E9764[];  /* sceCdRMode */
extern u32 D_001EF040;    /* requested byte count */

/*
 * Starts an asynchronous CD-ROM read on `slot` at byte `offset` for `size` bytes
 * into `dst_addr`, retrying up to D_001E9760 times. Returns 0 on success, -1 on error.
 */
s32 cdrom_read_async(s32 slot, u32 dst_addr, u32 size, u32 offset)
{
    s32 lsn;
    s32 attempt;

    if (D_001EEFA4 != 0) {
        return -1;
    }
    D_001EEFA4 = 1;

    /* Slot stride is 0x24 bytes; first word is file start LSN */
    lsn = *(s32 *)((u8 *)D_001EEFB0 + slot * 0x24);
    lsn += (s32)(offset >> 11);

    attempt = 0;
    while (attempt <= D_001E9760) {
        if (sceCdRead(lsn, (s32)(size >> 11), dst_addr, D_001E9764) == 1) {
            break;
        }
        attempt++;
    }

    if (attempt > D_001E9760) {
        sceCdGetError();
        D_001EEFA4 = 0;
        return -1;
    }

    D_001EF040 = size;
    return 0;
}
