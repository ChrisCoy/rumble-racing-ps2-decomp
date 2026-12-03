#include "ps2types.h"

extern void *audio_cmd_alloc(s32 cmd_id); /* func_001ABFB0 */
extern s32 D_001F31BC;                    /* audio enabled flag ($gp+0x1ACC) */

/* Queues IOP audio command 0x17 (speech setup) with `speech_id`. Returns 1 on success. */
s32 audio_cmd_speech_setup(u32 speech_id)
{
    if (D_001F31BC != 0) {
        u32 *pkt = (u32 *)audio_cmd_alloc(0x17);
        if (pkt != NULL) {
            pkt[1] = speech_id;
            return 1;
        }
    }
    return 0;
}
