/* @orig func_001B7C50 0x001B7C50 */
#include "ps2types.h"
#include "engine/video/mpeg.h"

extern void mpeg_bs_buf_add_ref(u32 chunk);

/* Enqueues a stream buffer chunk into the MPEG bitstream ring and retains a reference. */
s32 mpeg_bs_ring_push(MpegBsRing *ring, u32 chunk)
{
    u32 idx = ring->write_idx;
    u32 next = idx + 1;

    ring->write_idx = (next == MPEG_BS_RING_CAPACITY) ? 0 : next;
    ring->count += 1;
    ring->items[idx] = chunk;
    mpeg_bs_buf_add_ref(chunk);
    return (s32)idx;
}
