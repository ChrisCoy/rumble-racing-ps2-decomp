/* @orig func_001B9AD0 0x001B9AD0 */
#include "ps2types.h"
/* Tail-call thunk: keep frameless jump to match original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void fx_ring_clear_all(void);

/* Shuts down the glow/ring FX subsystem by destroying all active nodes. */
void fx_ring_sys_shutdown(void)
{
    fx_ring_clear_all();
}
