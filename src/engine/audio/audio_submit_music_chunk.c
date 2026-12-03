/* @orig func_001AC770 0x001AC770 */
#include "ps2types.h"

extern void *stream_music_ring_pop(void); /* pop next VAGM music chunk */
extern void audio_iop_submit(s32 kind, void *chunk, u32 size, s32 a3); /* func_001B6290 */

/**
 * audio_submit_music_chunk - pop the next queued VAGM music chunk and submit it to IOP (kind 3).
 *
 * Returns the popped chunk pointer (or NULL if the queue is empty).
 * 2 callers (audio_start_music_stream, func_001AB5F0).
 * @orig func_001AC770
 */
void *audio_submit_music_chunk(void)
{
    u8 *chunk;
    u8 *payload;

    chunk = (u8 *)stream_music_ring_pop();
    if (chunk != NULL) {
        payload = chunk + 0x40;
    } else {
        payload = NULL;
    }

    if (payload != NULL) {
        audio_iop_submit(3, chunk, *(u32 *)(chunk + 4), 0);
    }

    return chunk;
}
