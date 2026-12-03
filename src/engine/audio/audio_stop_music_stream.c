/* @orig func_001AC6B0 0x001AC6B0 */
#include "ps2types.h"

extern s32 D_001F31BC; /* +0x1acc($gp): audio enabled flag */
extern u32 D_001F36D4; /* music stream active flag */
extern void audio_cmd_alloc(s32 opcode); /* func_001ABFB0 */
extern void audio_poll_iop_reply(void); /* func_001AB860 */
extern void audio_submit_cmd_buffer(void); /* func_001ABA00 */
extern void stream_music_stop(void); /* func_001265F0 */

/**
 * audio_stop_music_stream - stop the active VAGM music stream and drain its pending buffers.
 *
 * Clears D_001F36D4, sends audio command opcode 9, stops playback helpers (001AB860, 001ABA00),
 * and flushes the stream ring via func_001265F0. 5 callers.
 * @orig func_001AC6B0
 */
void audio_stop_music_stream(void) {
    if (D_001F31BC != 0) {
        D_001F36D4 = 0;
        audio_cmd_alloc(9);
        audio_poll_iop_reply();
        audio_submit_cmd_buffer();
        stream_music_stop();
    }
}
