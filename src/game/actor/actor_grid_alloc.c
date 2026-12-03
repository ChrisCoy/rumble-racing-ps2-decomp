/* @orig func_0016D6A0 0x0016D6A0 */
#include "ps2types.h"

extern u32 D_001F25FC; /* number of sector buckets */
extern u32 D_001F2600; /* sector bucket array pointer */
extern u32 heap_alloc(u32 size, u32 type, u32 align);
extern void actor_grid_clear(void);

/* Allocates (track_len >> 2) + 1 sector buckets for actor collision hashing and zeroes them. */
void actor_grid_alloc(u32 track_len)
{
    D_001F25FC = (track_len >> 2) + 1;
    D_001F2600 = heap_alloc(D_001F25FC << 2, 2, 0x10);
    actor_grid_clear();
}
