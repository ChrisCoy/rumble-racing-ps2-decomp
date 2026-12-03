#include "ps2types.h"

extern void *stream_vagm_a_ring_pop(void);                       /* func_001266D0 */
extern void audio_iop_submit(s32 kind, void *buf, u32 size, s32 arg3); /* func_001B6290 */

/* Pops the next speech/VAGM-A stream chunk and submits it to IOP (kind 7). */
void *audio_submit_speech_chunk(void)
{
    void *chunk;
    u8 *payload;

    payload = NULL;
    chunk = stream_vagm_a_ring_pop();
    if (chunk != NULL) {
        payload = (u8 *)chunk + 0x40;
    }

    if (payload != NULL) {
        audio_iop_submit(7, chunk, *(u32 *)((u8 *)chunk + 4), 0);
    }

    return chunk;
}
