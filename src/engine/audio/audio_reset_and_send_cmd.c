/* @orig func_001ABF00 0x001ABF00 */
#include "ps2types.h"

extern void stream_voice_queue_clear(void); /* func_001255E0 */
extern void audio_stop_music_stream(void); /* func_001AC6B0 */
extern void stream_drain_reads(void); /* func_00125D30 */
extern void stream_update(void); /* func_001263D0 */
extern void audio_stop_speech_stream(void); /* func_001ACA80 */
extern void stream_drain_chunks(void); /* func_00126690 */
extern void audio_cmd_alloc(u32 opcode); /* func_001ABFB0 */
extern void audio_flush(void); /* func_001ACC00 */

/**
 * audio_reset_and_send_cmd - stop all active audio streams, enqueue an opcode, and flush to IOP.
 *
 * 3 callers (audio_set_pause, audio_reset_all, ...).
 * @orig func_001ABF00
 */
void audio_reset_and_send_cmd(u32 opcode) {
    stream_voice_queue_clear();
    audio_stop_music_stream();
    stream_drain_reads();
    stream_update();
    audio_stop_speech_stream();
    stream_drain_chunks();
    audio_cmd_alloc(opcode);
    audio_flush();
}
