#include "ps2types.h"

extern u8 D_001EF774; /* music VAGM ring state */
extern u32 audio_get_music_buffered_bytes(void); /* func_001AC8A0 */

/*
 * Returns non-zero if the music stream has enough buffered data (>= 0x919 bytes)
 * or is idle (state 0) so a voice cue can interrupt CD reads; returns 0 while stopping (3/4).
 */
u32 stream_music_can_interrupt(void)
{
    u8 state = D_001EF774;
    if (state == 3 || state == 4) {
        return 0;
    }
    if (state == 0) {
        return 1;
    }
    return audio_get_music_buffered_bytes() >= 0x919;
}
