/* @orig func_001AC710 0x001AC710 */
#include "ps2types.h"

extern void audio_iop_sync_ctrl(void); /* func_001AC700 */
extern void audio_iop_send_ctrl(s32 arg0, s32 arg1); /* func_001B62A0 */
extern void *audio_submit_music_chunk(void); /* func_001AC770 */
extern void audio_cmd_alloc(s32 opcode); /* func_001ABFB0 */
extern s32 D_001F31BC; /* +0x1acc($gp): audio enabled flag */
extern s32 D_001F36D4; /* music stream active flag */

/**
 * audio_start_music_stream - prime and start the VAGM music stream on the IOP.
 *
 * Called by stream_process_chunks once the VAGM music ring has buffered >= 2 chunks.
 * Resets stream state (001AC700, 001B62A0), sets D_001F36D4 = 1, submits two initial
 * music chunks via func_001AC770, and enqueues audio command opcode 1.
 * @orig func_001AC710
 */
s32 audio_start_music_stream(void) {
    s32 ret = 0;
    if (D_001F31BC != 0) {
        audio_iop_sync_ctrl();
        audio_iop_send_ctrl(2, 0);
        D_001F36D4 = 1; /* stored in the jal delay slot, i.e. before the call */
        ret = (s32)audio_submit_music_chunk();
        audio_submit_music_chunk();
        audio_cmd_alloc(1);
    }
    return ret;
}
