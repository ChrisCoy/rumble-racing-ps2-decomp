#include "ps2types.h"

extern void audio_cmd_alloc(s32 cmd_id);     /* func_001ABFB0 */
extern void audio_speech_on_iop_done(void);  /* func_001ACA50 */

/* Stops IOP speech playback (audio cmd 2) and triggers speech-done cleanup. */
void audio_speech_stop(void)
{
    audio_cmd_alloc(2);
    audio_speech_on_iop_done();
}
