/* @orig func_001B8730 0x001B8730 */
#include "ps2types.h"

extern void mpeg_bs_ring_push(void *ring, void *chunk);
extern void mpeg_bs_buf_release_ref(void *chunk);

extern void **D_001ED11C; /* 8-slot MPEG player table */

typedef struct MpegStreamChunkHdr {
    u8  _pad_00[0xC];
    s32 slot; /* 0x0C: target MPEG stream slot (0..7) */
} MpegStreamChunkHdr;

/* Routes an incoming 'MPG2' stream chunk to its bound MPEG player's bitstream ring, then drops stream ref. */
void mpeg_on_stream_chunk(MpegStreamChunkHdr *chunk)
{
    u8 *player = (u8 *)D_001ED11C[chunk->slot];
    if (player != NULL) {
        mpeg_bs_ring_push(player + 0x1DC800, chunk);
    }
    mpeg_bs_buf_release_ref(chunk);
}
