#include "ps2types.h"

typedef struct StreamVoiceQueueHdr {
    volatile u16 count; /* StreamSlot + 0x30 */
    volatile u16 head;  /* StreamSlot + 0x32 */
    u8           pad[0xD4];
} StreamVoiceQueueHdr;

extern s32 D_001EF9DC;                 /* active StreamSlot index */
extern StreamVoiceQueueHdr D_001EFA10[]; /* &D_001EF9E0[0] + 0x30 */

/* Clears the active stream slot's voice cue queue (count and head at +0x30/+0x32). */
void stream_voice_queue_clear(void)
{
    s32 idx = D_001EF9DC;
    if (idx >= 0) {
        D_001EFA10[idx].count = 0;
        D_001EFA10[idx].head = 0;
    }
}
