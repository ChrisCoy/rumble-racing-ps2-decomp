#include "ps2types.h"

extern void *audio_cmd_alloc(s32 cmd_id); /* func_001ABFB0 */

/* Emits IOP audio command 0x16 (speech cue) with `cue_id` and car voice tag (or -1). */
void audio_cmd_speech_cue(u32 cue_id, void *car)
{
    u32 *pkt = (u32 *)audio_cmd_alloc(0x16);
    if (pkt != NULL) {
        pkt[1] = cue_id;
        if (car != NULL) {
            u8 *tag_ptr = *(u8 **)((u8 *)car + 0x158);
            pkt[2] = (u32)*tag_ptr;
        } else {
            pkt[2] = 0xFFFFFFFF;
        }
    }
}
