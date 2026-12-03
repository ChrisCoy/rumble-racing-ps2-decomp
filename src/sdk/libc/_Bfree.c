/* @orig func_00119910 0x00119910 */
#include "ps2types.h"

struct Bigint {
    struct Bigint *next;
    s32 k;
};

struct Reent {
    u8 pad[0x4c];
    struct Bigint **freelist;
};

/* Return a Bigint block to its size-indexed free list in the reentrancy struct. */
void _Bfree(struct Reent *reent, struct Bigint *block) {
    if (block != 0) {
        struct Bigint **slot = &reent->freelist[block->k];
        block->next = *slot;
        *slot = block;
    }
}
