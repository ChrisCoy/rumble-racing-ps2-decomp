/* @orig func_001ABF60 0x001ABF60 */
#include "ps2types.h"

extern void audio_cmd_alloc(s32 opcode); /* func_001ABFB0 */
extern void audio_flush(void); /* func_001ACC00 */
extern void stream_music_start(s32 arg0); /* func_001262C0 */
extern void audio_reset_and_send_cmd(s32 opcode); /* func_001ABF00 */

/**
 * audio_set_pause - pause/stop audio (mode == 0 -> reset + cmd 5) or resume (cmd 4 + flush).
 *
 * 6 callers.
 * @orig func_001ABF60
 */
void audio_set_pause(s32 mode) {
    if (mode == 0) {
        audio_reset_and_send_cmd(5);
    } else {
        audio_cmd_alloc(4);
        audio_flush();
        stream_music_start(1);
    }
}
