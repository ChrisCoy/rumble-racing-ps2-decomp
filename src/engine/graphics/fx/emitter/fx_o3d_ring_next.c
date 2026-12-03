/* @orig func_00134B70 0x00134B70 */
#include "ps2types.h"

typedef struct FxO3dRing {
    s32  count;
    s32  index;
    u32 *items;
} FxO3dRing;

/* Returns the next 'o3d ' model handle from an FxO3dRing and wraps the cursor. */
u32 fx_o3d_ring_next(FxO3dRing *ring) {
    s32 idx = ring->index;
    ring->index = idx + 1;
    u32 *item = &ring->items[idx];
    if (ring->index < ring->count) {
        return *item;
    }
    ring->index = 0;
    return *item;
}
