/* @orig func_001ACC00 0x001ACC00 */
#include "ps2types.h"

extern void audio_poll_iop_reply(void); /* func_001AB860 */
extern void audio_submit_cmd_buffer(void); /* func_001ABA00 */

/**
 * audio_flush - poll the previous IOP audio reply and submit the queued command buffer.
 *
 * 7 callers.
 * @orig func_001ACC00
 */
void audio_flush(void) {
    audio_poll_iop_reply();
    audio_submit_cmd_buffer();
}
