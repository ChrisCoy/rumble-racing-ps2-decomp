#include "ps2types.h"

extern s32 audio_cmd_alloc(s32 cmd_id); /* func_001ABFB0 */

/* Queues IOP audio command 0x18 (start speech playback). Returns non-zero if queued. */
s32 audio_cmd_speech_play(void)
{
    return audio_cmd_alloc(0x18) != 0;
}
