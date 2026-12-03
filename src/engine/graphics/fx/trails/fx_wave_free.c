#include "ps2types.h"

/* Sibling-call tail jump matches the original frameless j heap_free. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void heap_free(u32 ptr); /* func_00121230 */

/*
 * fx_wave_free (@orig func_001D7790)
 *
 * Frees an expanding wave/ring FX node allocated by fx_wave_alloc.
 */
void fx_wave_free(u32 ptr)
{
    heap_free(ptr);
}
