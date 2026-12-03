/* @orig func_001B7BF0 0x001B7BF0 */
#include "ps2types.h"
/* Tail-call thunk: keep frameless jump to match original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void stream_buf_add_ref(void *buf);

/* Retains a reference to a queued MPEG bitstream buffer. */
void mpeg_bs_buf_add_ref(void *buf)
{
    stream_buf_add_ref(buf);
}
