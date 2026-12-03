/* @orig func_001221A0 0x001221A0 */
#include "ps2types.h"

extern s32 cdrom_alloc_slot(void); /* allocate free CD file slot */
extern void sprintf(void *buf, const void *fmt, ...); /* func_0011AA40 */
extern s32 sceCdDiskReady(s32 mode); /* func_001115B8 */
extern s32 sceCdSearchFile(void *entry, void *buf); /* func_0010FFC8 */

extern s32 D_001E9760;    /* -0x7f90($gp): CD search retry limit */
extern u8 D_001EEFB0[];   /* -0x2740($gp): CD file table (0x24 B per slot: sceCdlFILE + in_use) */
extern u8 D_001EEFD0[];   /* -0x2720($gp): +0x20 in_use byte of slot 0 */
extern u8 D_001E7980[];   /* "\\%s;1" ISO9660 path format string */

/**
 * cdrom_open - open a file on CD/DVD by path and return its slot handle.
 *
 * Allocates a 0x24-byte slot in D_001EEFB0 via func_00122160, formats "\\%s;1", retries
 * sceCdDiskReady(0) + sceCdSearchFile up to D_001E9760 times, and marks slot in_use = 1.
 * Returns the slot index (>= 0) on success, -2 if no free slot, or -1 if not found.
 * 3 callers (stream_open_av, stream_reopen, func_00125F30).
 * @orig func_001221A0
 */
s32 cdrom_open(const char *path) {
    u8 iso_path[64];
    s32 slot;
    s32 retry;
    s32 offset;

    slot = cdrom_alloc_slot();
    if (slot < 0) {
        return -2;
    }

    sprintf(iso_path, D_001E7980, path);
    offset = slot * 36;

    for (retry = 0; retry <= D_001E9760; retry++) {
        sceCdDiskReady(0);
        if (sceCdSearchFile(&D_001EEFB0[offset], iso_path) != 0) {
            D_001EEFD0[offset] = 1;
            break;
        }
    }

    if (retry <= D_001E9760) {
        return slot;
    }
    return -1;
}
