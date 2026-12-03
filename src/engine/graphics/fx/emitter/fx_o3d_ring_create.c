/* @orig func_00134A50 0x00134A50 */
#include "ps2types.h"
#include "engine/resource/res.h"

typedef struct FxO3dRing {
    s32  count;
    s32  index;
    u32 *items;
} FxO3dRing;

extern void *heap_alloc(s32 size, s32 type, s32 align);
extern void heap_free(void *ptr);
extern u32 *res_find(s32 tag, s32 id);

/* Allocates a round-robin ring of 'o3d ' model handles for resource IDs [start_id..end_id]. */
FxO3dRing *fx_o3d_ring_create(s32 start_id, s32 end_id) {
    FxO3dRing *ring;
    s32 count;
    s32 i;

    ring = (FxO3dRing *)heap_alloc(sizeof(FxO3dRing), 2, 0x40);
    if (ring == NULL) {
        return NULL;
    }

    count = (end_id - start_id) + 1;
    ring->count = count;
    ring->items = (u32 *)heap_alloc(count * sizeof(u32), 2, 0x40);
    if (ring->items == NULL) {
        heap_free(ring);
        return NULL;
    }

    for (i = 0; i < ring->count; i++) {
        ring->items[i] = *res_find(RES_FOURCC('o', '3', 'd', ' '), start_id + i);
    }

    ring->index = 0;
    return ring;
}
