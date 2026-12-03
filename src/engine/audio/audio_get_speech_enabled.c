#include "ps2types.h"

/* Returns the speech-enabled flag byte at $gp+0x1FD9. */
s32 audio_get_speech_enabled(void)
{
    return GP8(0x1FD9);
}
