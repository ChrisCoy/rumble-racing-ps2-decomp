#include "ps2types.h"

extern void audio_set_speech_emitter(s32 arg0, s32 arg1); /* func_001AC8D0 */
extern void stream_speech_on_finish(void); /* func_00125120 */

/* IOP speech-completion handler: resets speech channel state and notifies the streamer. */
void audio_speech_on_iop_done(void)
{
    audio_set_speech_emitter(-1, 0);
    stream_speech_on_finish();
}
