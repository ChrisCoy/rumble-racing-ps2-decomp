/* @orig func_001AB430 0x001AB430 */
#include "ps2types.h"
/* Tail-call thunk: keep frameless jump to match original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void fx_trail_clear_all(void);

/* Shuts down the FX trail subsystem by clearing all active trails. */
void fx_trail_sys_shutdown(void)
{
    fx_trail_clear_all();
}
