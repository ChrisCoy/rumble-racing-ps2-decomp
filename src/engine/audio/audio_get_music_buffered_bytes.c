#include "ps2types.h"

extern s32 audio_iop_music_ring_count(void); /* func_001B68D0 */

/* Returns the number of buffered music stream bytes (buffered blocks * 0x48C). */
s32 audio_get_music_buffered_bytes(void)
{
    return audio_iop_music_ring_count() * 0x48c;
}
