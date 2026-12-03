/* @orig func_001B7B70 0x001B7B70 */
#include "ps2types.h"

extern void res_dispatch_chunks(void);
extern s32 D_001DD808[]; /* offset +0x1008 (MpegBsRing.count) into D_001DC800 */

/* Pumps pending resource chunks and returns the queued count for the MPEG bitstream ring at ring_offset. */
s32 mpeg_bs_ring_count(s32 ring_offset)
{
    res_dispatch_chunks();
    return *(s32 *)((u8 *)D_001DD808 + ring_offset);
}
