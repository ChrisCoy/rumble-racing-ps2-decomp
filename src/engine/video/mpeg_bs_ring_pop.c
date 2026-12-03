/* @orig func_001B7CB0 0x001B7CB0 */
#include "ps2types.h"
#include "engine/video/mpeg.h"

/* Pops the next queued chunk from the MPEG bitstream ring, or returns 0 if empty. */
u32 mpeg_bs_ring_pop(volatile MpegBsRing *ring)
{
    s32 count;
    s32 idx;
    u32 chunk;

    count = ring->count;
    if (count == 0) {
        return 0;
    }

    idx = (s32)ring->read_idx;
    chunk = ring->items[idx];

    idx++;
    ring->read_idx = (u32)idx;

    if (ring->read_idx == MPEG_BS_RING_CAPACITY) {
        ring->read_idx = 0;
    }

    ring->count = ring->count - 1;

    return chunk;
}
