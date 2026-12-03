/* @orig func_001B7C10 0x001B7C10 */
#include "ps2types.h"
#include "engine/video/mpeg.h"

/* Resets an MPEG bitstream ring buffer (indices, count, and all 1024 item slots). */
void mpeg_bs_ring_init(MpegBsRing *ring)
{
    u32 *slot = ring->items;
    s32 i;

    ring->write_idx = 0;
    ring->read_idx = 0;
    ring->count = 0;
    for (i = 0; i < MPEG_BS_RING_CAPACITY; i += 2) {
        slot[0] = 0;
        slot[1] = 0;
        slot += 2;
    }
}
