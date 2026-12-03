/* @orig func_00121670 0x00121670 */
#include "ps2types.h"

extern void *heap_alloc(s32 total_size, void *heap_id, s32 alignment);

/**
 * Allocates a 16-byte-aligned fixed-size freelist pool of `count` items (each
 * rounded up to a 16-byte multiple) with a 16-byte header (+0 item_size,
 * +4 end_ptr, +8 capacity, +10 free_count, +12 head) and chains all items.
 *
 * @orig func_00121670
 */
void *freelist_pool_create(s32 count, s32 item_size, void *heap_id)
{
    u32 aligned_item_size;
    s32 total_alloc_size;
    u8 *pool;

    aligned_item_size = (item_size + 0xF) & ~0xF;
    total_alloc_size = count * aligned_item_size + 0x10;
    pool = (u8 *)heap_alloc(total_alloc_size, heap_id, 0x10);
    if (pool != NULL) {
        *(s16 *)(pool + 8) = (s16)count;
        *(s16 *)(pool + 10) = (s16)count;
        *(u32 *)(pool + 0) = aligned_item_size;
        *(u32 *)(pool + 4) = (u32)(pool + total_alloc_size);
        {
            u8 *cur = pool + 0x10;
            void *prev = NULL;
            s32 n = count;
            if (n != 0) {
                do {
                    *(void **)cur = prev;
                    prev = cur;
                    cur += aligned_item_size;
                    n--;
                } while (n != 0);
            }
            *(void **)(pool + 12) = prev;
        }
    }
    return pool;
}
