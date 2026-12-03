/* @orig func_001B94F0 0x001B94F0 */
#include "ps2types.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

struct FxRingSubItem {
    u8 pad[4];
    u32 flags;
};

struct FxRing {
    u8 pad_00[0x70];
    struct FxRingSubItem *sub_70;
    struct FxRingSubItem *sub_74;
    struct FxRingSubItem *sub_78;
};

extern void heap_free(u32 ptr); /* func_00121230 */

/**
 * Destroys a ring FX object: marks its three sub-items (+0x78, +0x70, +0x74)
 * dead via bit 31 (0x80000000), then tail-calls heap_free.
 *
 * @orig func_001B94F0
 */
void fx_ring_destroy(struct FxRing *ring)
{
    struct FxRingSubItem *item;

    item = ring->sub_78;
    if (item != NULL) {
        item->flags |= 0x80000000;
    }
    item = ring->sub_70;
    if (item != NULL) {
        item->flags |= 0x80000000;
    }
    item = ring->sub_74;
    if (item != NULL) {
        item->flags |= 0x80000000;
    }
    heap_free((u32)ring);
}
