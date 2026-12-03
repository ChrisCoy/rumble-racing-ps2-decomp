#include "ps2types.h"

extern void heap_free(u32 ptr); /* func_00121230 */

/* Frees a freelist pool's backing buffer (`*pool_buf`) if non-NULL and clears it. */
void freelist_pool_free(u32 *pool_buf)
{
    u32 buf = *pool_buf;
    if (buf != 0) {
        heap_free(buf);
        *pool_buf = 0;
    }
}
