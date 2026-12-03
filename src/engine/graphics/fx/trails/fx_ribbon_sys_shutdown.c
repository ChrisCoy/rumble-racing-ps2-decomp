#include "ps2types.h"

/* Sibling-call tail jump matches the original frameless j heap_free. */
#pragma GCC optimize ("optimize-sibling-calls")

extern u32 *D_001ED8E8;
extern void heap_free(u32 ptr); /* func_00121230 */

/*
 * fx_ribbon_sys_shutdown (@orig func_001BE430)
 *
 * Frees the double-buffered ribbon trail pool allocated by fx_ribbon_sys_init.
 */
void fx_ribbon_sys_shutdown(void)
{
    heap_free(*D_001ED8E8);
}
