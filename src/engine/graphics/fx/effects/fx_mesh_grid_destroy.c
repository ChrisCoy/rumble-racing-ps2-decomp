/* @orig func_001BFE10 0x001BFE10 */
#include "ps2types.h"

extern void heap_free(void *ptr);

/**
 * Destroys a mesh-grid FX object by freeing its three sub-buffers (+0x48, +0x44,
 * +0x40) and then freeing the object itself.
 *
 * @orig func_001BFE10
 */
void fx_mesh_grid_destroy(void *grid)
{
    u8 *base = (u8 *)grid;

    heap_free(*(void **)(base + 0x48));
    heap_free(*(void **)(base + 0x44));
    heap_free(*(void **)(base + 0x40));
    heap_free(grid);
}
