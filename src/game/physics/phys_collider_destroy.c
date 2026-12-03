/* @orig func_0014C820 0x0014C820 */
#include "ps2types.h"

extern void heap_free(u32 ptr);

/* Frees a physics collider and, if flag bit 31 (+0x1A0) is set, its owned PhysBody at +0x0C. */
void phys_collider_destroy(u8 *collider)
{
    if (collider != NULL) {
        if (*(u32 *)(collider + 0x1a0) & 0x80000000) {
            heap_free(*(u32 *)(collider + 0xc));
        }
        heap_free((u32)collider);
    }
}
