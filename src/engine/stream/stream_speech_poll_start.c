#include "ps2types.h"

extern u32 D_001EF9C0; /* active speech stream ID */
extern u8 D_001EF9C4;  /* speech stream state flags */
extern u8 *D_001F22B8;
extern u8 *D_001EF648;

extern void stream_chunk_release_drain(void); /* func_00126830 */
extern void audio_cmd_speech_setup(u32 speech_id); /* func_001AC820 */
extern u8 audio_cmd_speech_play(void);             /* func_001AC870 */
extern void stream_speech_on_finish(void);         /* func_00125120 */

/*
 * Pumps pending stream chunks and, if a speech cue is ready (bit 0x04) and not
 * already playing/done (bits 0x08 | 0x30 clear), triggers IOP speech playback.
 */
void stream_speech_poll_start(u32 *out_speech_id)
{
    u8 status;

    stream_chunk_release_drain();

    if (out_speech_id != NULL) {
        *out_speech_id = D_001EF9C0;
    }

    status = D_001EF9C4;
    if ((status & 0x04) != 0 && (status & 0x08) == 0 && (status & 0x30) == 0) {
        D_001EF9C4 = status | 0x30;
        audio_cmd_speech_setup(D_001EF9C0);
        if (audio_cmd_speech_play() == 0) {
            D_001EF648 = D_001F22B8 + 0x3390;
            D_001EF9C4 = D_001EF9C4 & ~0x20;
            stream_speech_on_finish();
        } else {
            D_001EF648 = D_001F22B8 + 0x3390;
            D_001EF9C4 = D_001EF9C4 & ~0x20;
        }
    }
}
