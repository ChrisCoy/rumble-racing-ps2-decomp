/* @orig func_001267C0 0x001267C0 */
#include "ps2types.h"

extern void stream_buf_release_ref(void *chunk); /* func_00125090 */
extern u32 D_001EF890[64]; /* released chunk ring */
extern s32 D_001EF990;     /* released chunk ring write index */

/**
 * stream_chunk_release_enqueue - push a finished audio chunk onto release ring D_001EF890[64].
 *
 * If the ring slot is already occupied, releases immediately via stream_buf_release_ref.
 * 3 callers (stream_music_ring_flush, stream_vagm_a_ring_flush, func_001ABD80).
 * @orig func_001267C0
 */
void stream_chunk_release_enqueue(u32 chunk)
{
    if (D_001EF890[D_001EF990] == 0) {
        D_001EF890[D_001EF990] = chunk;
        D_001EF990++;
        if (D_001EF990 >= 0x40) {
            D_001EF990 = 0;
        }
    } else {
        stream_buf_release_ref((void *)chunk);
    }
}
