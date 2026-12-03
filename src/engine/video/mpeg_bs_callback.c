/* @orig func_001B7D10 0x001B7D10 */
#include "ps2types.h"
#include "engine/video/mpeg.h"

extern void mpeg_bs_buf_release_ref(void *buf);
extern MpegBsChunk *mpeg_bs_ring_pop(u8 *ring);
extern void sceMpegInit(void);
extern void sceMpegAddBs(s32 mpeg_ctx, void *data, s32 len);

extern u8 D_001DC800[];   /* MpegBsRing array base */
extern void *D_001DD858[]; /* active chunk pointer per stream offset */
extern u8 D_001DD872[];   /* stream underrun/EOF flag per stream offset */

/* sceMpeg bitstream callback: releases the previous chunk, pops the next, and feeds sceMpegAddBs. */
u32 mpeg_bs_callback(s32 mpeg_ctx, s32 cb_data, s32 ring_offset)
{
    void **active_slot;
    MpegBsChunk *chunk;

    (void)cb_data;
    active_slot = (void **)((u8 *)&D_001DD858 + ring_offset);
    if (*active_slot != NULL) {
        mpeg_bs_buf_release_ref(*active_slot);
        *active_slot = NULL;
    }

    chunk = mpeg_bs_ring_pop(D_001DC800 + ring_offset);
    *active_slot = chunk;

    if (chunk == NULL) {
        sceMpegInit();
        D_001DD872[ring_offset] = 1;
        return 0;
    }

    if (chunk->keep_trailer == 0) {
        sceMpegAddBs(mpeg_ctx, chunk->payload, chunk->data_size - 0x10);
    } else {
        sceMpegAddBs(mpeg_ctx, chunk->payload, chunk->data_size);
    }

    return 1;
}
