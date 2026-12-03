/* @orig func_00122290 0x00122290 */
#include "ps2types.h"

typedef struct CdFileSlotSize {
    u32 size;             /* +0x04 (sceCdlFILE.size) of D_001EEFB0[handle] */
    u8 pad[0x20];
} CdFileSlotSize;

extern CdFileSlotSize D_001EEFB4[];

/**
 * cdrom_file_size - return the byte size (sceCdlFILE.size) of an open CD file slot.
 *
 * 3 callers (stream_open_av, stream_reopen, func_00125F30).
 * @orig func_00122290
 */
u32 cdrom_file_size(s32 handle) {
    return D_001EEFB4[handle].size;
}
