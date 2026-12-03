/* @orig func_001ACA80 0x001ACA80 */
#include "ps2types.h"

extern s32 D_001F31BC; /* +0x1acc($gp): audio enabled flag */
extern u32 D_001F36D0; /* speech/VAGM-A stream active flag */
extern void audio_cmd_alloc(s32 opcode); /* func_001ABFB0 */
extern void audio_poll_iop_reply(void); /* func_001AB860 */
extern void audio_submit_cmd_buffer(void); /* func_001ABA00 */
extern void stream_vagm_a_stop(void); /* func_001266A0 */

/**
 * audio_stop_speech_stream - stop the secondary/speech audio stream and drain its buffers.
 *
 * Clears D_001F36D0, enqueues audio command opcode 14, polls/submits the command buffer,
 * and flushes via func_001266A0. Caller: audio_reset_and_send_cmd.
 * @orig func_001ACA80
 */
void audio_stop_speech_stream(void) {
    if (D_001F31BC != 0) {
        D_001F36D0 = 0;
        audio_cmd_alloc(14);
        audio_poll_iop_reply();
        audio_submit_cmd_buffer();
        stream_vagm_a_stop();
    }
}
