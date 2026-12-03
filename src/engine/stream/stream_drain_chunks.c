/* @orig func_00126690 0x00126690 */
#include "ps2types.h"

/* Sibling-call tail jump matches the original frameless j stream_chunk_release_drain. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void stream_chunk_release_drain(void); /* func_00126610 */

/*
 * stream_drain_chunks (@orig func_00126690)
 *
 * Public wrapper that drains pending released audio stream chunks.
 */
void stream_drain_chunks(void)
{
    stream_chunk_release_drain();
}
