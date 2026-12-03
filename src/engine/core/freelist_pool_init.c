#include "ps2types.h"

extern void *heap_alloc(u32 size, u32 mode, u32 alignment); /* func_00120E60 */

/*
 * Allocates `count * item_size` bytes (64-byte aligned), links all items into
 * a singly-linked free list at `pool[2]`, and clears the active list `pool[1]`.
 * Returns 1 on success, 0 on allocation failure.
 */
s32 freelist_pool_init(u8 **pool, s32 item_size, s32 count)
{
    s32 i;
    u8 *buffer;
    s32 offset;

    buffer = (u8 *)heap_alloc(count * item_size, 2, 0x40);
    *pool = buffer;
    if (buffer == NULL) {
        return 0;
    }

    if (count - 1 > 0) {
        offset = 0;
        i = 0;
        do {
            *(u8 **)(*pool + offset) = *pool + (i + 1) * item_size;
            i++;
            offset += item_size;
        } while (i < count - 1);
    } else {
        i = 0;
    }

    *(u8 **)(*pool + i * item_size) = NULL;
    pool[2] = *pool;
    pool[1] = NULL;
    return 1;
}
