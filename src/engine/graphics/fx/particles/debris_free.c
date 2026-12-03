/* @orig func_001C2A50 0x001C2A50 */
#include "ps2types.h"
/* Tail-call thunk: keep frameless jump to match original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void heap_free(u32 ptr);

/* Frees a debris ('ExpF') instance node. */
void debris_free(u32 ptr)
{
    heap_free(ptr);
}
