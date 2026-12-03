#include "ps2types.h"

extern void *decal_pool_alloc_strip(u8 *pool); /* func_001CF6E0 */

/*
 * decal_pool_begin_strip (@orig func_001CF7A0)
 *
 * Allocates a fresh decal strip from the pool and stores it as the pool's
 * active strip pointer at pool+0x23FA8.
 */
void *decal_pool_begin_strip(u8 *pool)
{
    void *strip = decal_pool_alloc_strip(pool);
    *(void **)(pool + 0x23FA8) = strip;
    return strip;
}
