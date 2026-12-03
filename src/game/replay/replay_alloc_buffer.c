/* @orig func_001C86F0 0x001C86F0 */
#include "ps2types.h"

extern u32 heap_alloc(u32 size, u32 heap_id, u32 align);
extern u32 D_001F4D30;
extern u8 *D_001F21C0;

/**
 * Allocates the 0x7F828-byte replay input buffer into D_001F4D30 if not already
 * allocated. Clears `*(u32 *)(D_001F21C0 + 0x2C)` on allocation failure.
 *
 * @orig func_001C86F0
 */
void replay_alloc_buffer(void)
{
    if (D_001F4D30 == 0) {
        D_001F4D30 = heap_alloc(0x7F828, 0, 0x10);
        if (D_001F4D30 == 0) {
            *(u32 *)(D_001F21C0 + 0x2C) = 0;
        }
    }
}
