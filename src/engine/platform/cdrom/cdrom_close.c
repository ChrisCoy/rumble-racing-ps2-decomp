/* @orig func_00122270 0x00122270 */
#include "ps2types.h"

typedef struct CdFileSlotFlag {
    u8 in_use;            /* +0x20 of D_001EEFB0[handle] */
    u8 pad[0x23];
} CdFileSlotFlag;

extern CdFileSlotFlag D_001EEFD0[];

/**
 * cdrom_close - release an open CD file slot by clearing its in-use byte.
 *
 * Returns 0. 3 callers (stream_open_av, stream_reopen, func_00125E30).
 * @orig func_00122270
 */
s32 cdrom_close(s32 handle) {
    D_001EEFD0[handle].in_use = 0;
    return 0;
}
