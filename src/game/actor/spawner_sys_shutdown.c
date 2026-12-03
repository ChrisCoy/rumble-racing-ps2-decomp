/* @orig func_00127540 0x00127540 */
#include "ps2types.h"
/* Tail-call thunk: keep frameless jump to match original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern u32 D_001F0188;
extern void heap_free(u32 ptr);

/* Frees the actor spawner list allocated by spawner_sys_init. */
void spawner_sys_shutdown(void)
{
    heap_free(D_001F0188);
}
