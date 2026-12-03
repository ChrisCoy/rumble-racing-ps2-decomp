/* @orig func_001AC7D0 0x001AC7D0 */
#include "ps2types.h"

extern s32 audio_iop_submit(u8 kind, void *chunk, s32 size, s32 a3); /* func_001B6290 */

/**
 * audio_submit_vagb_chunk - validate 64-byte alignment of a 'VAGB' chunk and submit it to IOP (kind 4).
 *
 * Returns 1 if submitted, 0 if size is not 64-byte aligned.
 * Caller: stream_process_chunks.
 * @orig func_001AC7D0
 */
s32 audio_submit_vagb_chunk(u8 *chunk)
{
    s32 size = *(s32 *)(chunk + 4);
    if ((size % 64) != 0) {
        return 0;
    }
    audio_iop_submit(4, chunk, size, 0);
    return 1;
}
