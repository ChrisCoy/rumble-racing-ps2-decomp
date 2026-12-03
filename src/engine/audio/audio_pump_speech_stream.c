#include "ps2types.h"

extern void stream_drain_chunks(void); /* func_00126690 */
extern s32 audio_iop_speech_ring_free_slots(void); /* func_001B6950 */
extern void audio_submit_speech_chunk(s32 arg0); /* func_001ACB30 */
extern s32 D_001F36D0;                             /* speech stream active flag */

/* Pumps pending speech stream chunks while the speech stream is active and IOP slots are free. */
void audio_pump_speech_stream(void)
{
    stream_drain_chunks();
    if (D_001F36D0 != 0) {
        if (audio_iop_speech_ring_free_slots() != 0) {
            audio_submit_speech_chunk(0);
        }
    }
}
