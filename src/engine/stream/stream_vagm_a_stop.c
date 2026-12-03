/* @orig func_001266A0 0x001266A0 */
#include "ps2types.h"

extern u8 D_001EF768; /* VAGM ring A state */
extern void stream_vagm_a_ring_flush(void); /* func_00126730 */

/**
 * stream_vagm_a_stop - flush VAGM ring A if active and clear D_001EF768.
 *
 * 2 callers (func_001ABD80, audio_stop_speech_stream).
 * @orig func_001266A0
 */
void stream_vagm_a_stop(void) {
    if (D_001EF768 != 0) {
        stream_vagm_a_ring_flush();
        D_001EF768 = 0;
    }
}
