/* @orig func_001C2F60 0x001C2F60 */
#include "ps2types.h"
/* Tail-call thunk: keep frameless jump to match original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void debris_clear_all(void);

/* Shuts down the debris subsystem by freeing all active debris instances. */
void debris_sys_shutdown(void)
{
    debris_clear_all();
}
