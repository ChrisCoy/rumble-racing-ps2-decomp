/* @orig func_001CA010 0x001CA010 */
#include "ps2types.h"

extern void *heap_alloc(u32 size, u32 heap_id, u32 align);
extern void *D_001ED9F0;

/**
 * Initializes the minimap subsystem: allocates a 0xFA00-byte VIF buffer into
 * D_001ED9F0+0x04 and resets minimap state fields (+0x0C, +0x20, +0x340, +0x654).
 *
 * @orig func_001CA010
 */
void minimap_sys_init(void)
{
    u8 *ctx;
    void *buf = heap_alloc(0xFA00, 2, 0x10);

    ctx = (u8 *)D_001ED9F0;
    *(void **)(ctx + 0x004) = buf;
    *(u32 *)(ctx + 0x020) = 0;
    *(u32 *)(ctx + 0x340) = 1;
    *(u32 *)(ctx + 0x00C) = 0;
    *(u32 *)(ctx + 0x654) = 0;
}
