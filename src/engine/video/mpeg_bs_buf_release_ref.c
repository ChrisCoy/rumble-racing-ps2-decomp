/* @orig func_001B7C00 0x001B7C00 */
#include "ps2types.h"
/* Tail-call thunk: keep frameless jump to match original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void stream_buf_release_ref(void *buf);

/* Releases a reference to a consumed MPEG bitstream buffer. */
void mpeg_bs_buf_release_ref(void *buf)
{
    stream_buf_release_ref(buf);
}
