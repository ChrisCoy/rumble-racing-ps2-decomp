/* @orig func_001CFD00 0x001CFD00 */
#include "ps2types.h"

extern s32 heap_alloc(s32 size, s32 type, s32 align);
extern void util_mem_set(s32 dst, s32 val, s32 size);
extern void decal_pool_begin_strip(s32 pool);

/* Allocates a 0x23FC0-byte decal strip pool (30 x 0x1330-byte strips) and links it into the global list. */
s32 decal_pool_create(void) {
    s32 pool;
    s32 head;
    s32 prev;
    s32 i;
    s32 strip;

    pool = heap_alloc(0x23fc0, 2, 0x10);
    *(s32 *)(pool + 0x23fa0) = pool;
    *(s32 *)(pool + 0x23fa4) = pool;

    head = *(s32 *)(GP32(-0x3BC4) + 0x3ec);
    if (head != 0) {
        *(s32 *)(pool + 0x23fa0) = head;
        prev = *(s32 *)(*(s32 *)(GP32(-0x3BC4) + 0x3ec) + 0x23fa4);
        *(s32 *)(pool + 0x23fa4) = prev;
        if (prev != 0) {
            *(s32 *)(prev + 0x23fa0) = pool;
        }
        *(s32 *)(*(s32 *)(GP32(-0x3BC4) + 0x3ec) + 0x23fa4) = pool;
    }
    *(s32 *)(GP32(-0x3BC4) + 0x3ec) = pool;

    *(s32 *)(pool + 0x23fac) = 0;
    *(s32 *)(pool + 0x23fb4) = 0;
    *(s32 *)(pool + 0x23fb0) = 0;

    i = 0;
    strip = pool;
    do {
        util_mem_set(strip, 0, 0x60);
        i++;
        strip += 0x1330;
    } while (i < 30);

    decal_pool_begin_strip(pool);
    return pool;
}
