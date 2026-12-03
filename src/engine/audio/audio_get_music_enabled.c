#include "ps2types.h"

/* Returns the music-enabled flag byte at $gp+0x1FD6. */
s32 audio_get_music_enabled(void)
{
    return GP8(0x1FD6);
}
