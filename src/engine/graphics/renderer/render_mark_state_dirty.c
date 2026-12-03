/* @orig func_0012DEB0 0x0012DEB0 */
#include "ps2types.h"

/*
 * Sets specific bitmasks in 64-bit fields of the global subsystem structure:
 *  - offset 0x600 |= 0x07DFFFFFULL
 *  - offset 0x330 |= 0xFFBFFFFFULL
 *  - offset 0x3F0 |= 0xFFBFFFFFULL
 *
 * Notice the original code uses 64-bit loads and stores (ld/sd) and 64-bit shifts (dsll),
 * reloading the pointer from -0x7b50($gp) before each access.
 */

extern u8 *g_render_state;

void render_mark_state_dirty(void)
{
    volatile u8 *p1 = g_render_state;
    *(volatile u64 *)(p1 + 0x600) |= 0x07DFFFFFULL;

    volatile u8 *p2 = g_render_state;
    *(volatile u64 *)(p2 + 0x330) |= 0xFFBFFFFFULL;

    volatile u8 *p3 = g_render_state;
    *(volatile u64 *)(p3 + 0x3F0) |= 0xFFBFFFFFULL;
}
