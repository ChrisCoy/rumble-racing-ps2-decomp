/* @orig func_00109C60 0x00109C60 */
#include "ps2types.h"
extern void _sceSDC(u32 start, u32 end);
/**
 * SyncDCache - libkernel wrapper: writes back the data cache for [start, end), both rounded down to 64-byte lines
 * (_sceSDC), with interrupts disabled. Callers: _send_to_iop, scePadGetDmaStr (buffers the DMA will read).
 * @orig func_00109C60
 */
void SyncDCache(void *start, void *end) {
    u32 eie = ps2_mfc0_status() & 0x10000u;
    if (eie) ps2_di();
    _sceSDC((u32)start & 0xffffffc0u, (u32)end & 0xffffffc0u);
    if (eie) ps2_ei();
}
