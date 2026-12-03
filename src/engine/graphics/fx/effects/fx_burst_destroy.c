/* @orig func_001A8B70 0x001A8B70 */
#include "ps2types.h"

extern void heap_free(void *ptr);

struct FxBurst {
    u8 pad0[0x9C];
    void *ring_verts;  /* 0x9C */
    void *sub_buf;     /* 0xA0 */
};

/**
 * Destroys a shockwave/burst FX object by freeing its optional sub-buffers
 * (+0xA0, +0x9C) and then freeing the object itself.
 *
 * @orig func_001A8B70
 */
void fx_burst_destroy(struct FxBurst *burst)
{
    if (burst->sub_buf != NULL) {
        heap_free(burst->sub_buf);
    }
    if (burst->ring_verts != NULL) {
        heap_free(burst->ring_verts);
    }
    heap_free(burst);
}
