/* @orig func_001265F0 0x001265F0 */
#include "ps2types.h"

extern void stream_music_ring_flush(void); /* func_00126560 */

extern u8 D_001EF774;       /* VAGM music ring state */
extern u8 D_001EF9C4;
extern s32 D_001EF9DC;      /* active stream slot index */
extern u8 D_001EF9F0[];     /* StreamSlot[0].paused (+0x10 of D_001EF9E0) */

/**
 * stream_music_stop - pause the active stream (unless D_001EF9C4 & 0x40), flush music ring, clear D_001EF774.
 *
 * 3 callers (stream_process_chunks, func_001ABD80, audio_stop_music_stream).
 * @orig func_001265F0
 */
void stream_music_stop(void)
{
    if (D_001EF774 != 0) {
        if ((D_001EF9C4 & 0x40) == 0) {
            D_001EF9F0[D_001EF9DC * 216] = 1;
        }
        stream_music_ring_flush();
        D_001EF774 = 0;
    }
}
