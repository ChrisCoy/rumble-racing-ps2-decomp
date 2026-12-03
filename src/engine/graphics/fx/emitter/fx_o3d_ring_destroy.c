/* @orig func_00134B40 0x00134B40 */
#include "ps2types.h"

extern void heap_free(void *ptr);

/* Frees an FxO3dRing's item array and the ring descriptor itself. */
void fx_o3d_ring_destroy(void **ring)
{
    heap_free(ring[2]);
    heap_free(ring);
}
