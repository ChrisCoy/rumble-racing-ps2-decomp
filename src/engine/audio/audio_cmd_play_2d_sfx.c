#include "ps2types.h"

extern void *audio_cmd_alloc(s32 cmd_id); /* func_001ABFB0 */

/* Queues IOP audio command 0x13 (2D SFX playback) with `sfx_id`, `channel`, and `param`. */
void audio_cmd_play_2d_sfx(u16 sfx_id, u8 channel, u32 param)
{
    u8 *pkt = (u8 *)audio_cmd_alloc(0x13);
    if (pkt != NULL) {
        *(u16 *)(pkt + 2) = sfx_id;
        *(u8 *)(pkt + 1) = channel;
        *(u32 *)(pkt + 4) = param;
    }
}
