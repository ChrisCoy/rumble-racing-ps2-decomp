/* @orig func_0010EB40 0x0010EB40 */
#include "ps2types.h"

/*
 * scePadGetDmaStr (0x0010EB40)
 *
 * Retrieves a pointer to the active DMA buffer/structure for the specified pad port and slot.
 * Computes the table entry based on port (param_1) and slot (param_2), invokes func_00109C60
 * to synchronize or update the state, and returns either the buffer or an offset buffer (+0x80)
 * depending on which buffer index/counter is ahead.
 */

extern void SyncDCache(void *pad_obj, void *buffer);
extern u8 *D_001FA090[];

void *scePadGetDmaStr(s32 port, s32 slot) {
    u8 *pad;
    s32 val1;
    s32 val2;

    pad = *(u8 **)((u8 *)&D_001FA090 + port * 0x70 + slot * 0x1C);

    SyncDCache(pad, pad + 0x100);

    val1 = *(s32 *)(pad + 0x58);
    val2 = *(s32 *)(pad + 0xD8);

    return pad + ((val1 < val2) ? 0x80 : 0);
}
