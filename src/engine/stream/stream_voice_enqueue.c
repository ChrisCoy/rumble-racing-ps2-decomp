/* @orig func_00125200 0x00125200 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 audio_get_speech_enabled(void);

/*
 * Global variables at addresses:
 * 0x001ef9c4 (-0x1d2c($gp))
 * 0x001ef9dc (-0x1d14($gp))
 * 0x001ef9e0 (-0x1d10($gp))
 * 0x001f21e4 (0x0af4($gp))
 */
extern u8 D_001EF9C4;
extern s32 D_001EF9DC;
extern u8 D_001EF9E0[];
extern u8 D_001F21E4;

typedef struct QueueEntry {
    u16 param1;   /* offset 0x00 (+0x34 from base) */
    u8 flag;      /* offset 0x02 (+0x36) */
    u8 pad[5];    /* offset 0x03 */
    u32 param2;   /* offset 0x08 (+0x3c) */
} QueueEntry;

typedef struct QueueStruct {
    u8 pad[0x30];
    s16 count;             /* offset 0x30 */
    s16 head;              /* offset 0x32 */
    QueueEntry entries[8]; /* offset 0x34 */
} QueueStruct;

/*
 * func_00125200:
 * Enqueues an entry if conditions are met and queue is not full (< 8).
 * Multiplier 0xd8 = 216 bytes per entry in D_001EF9E0 array.
 */
s32 stream_voice_enqueue(u16 param_1, u32 param_2, s32 param_3) {
    QueueStruct *queue;
    s32 slot;

    queue = (QueueStruct *)&D_001EF9E0[D_001EF9DC * 216];

    if (param_3 != 0) {
        if (queue->count > 0) {
            return 0;
        }
        if ((D_001EF9C4 & 0x70) != 0) {
            return 0;
        }
    }

    if (D_001F21E4 < 5 && audio_get_speech_enabled() != 0) {
        if (queue->count < 8) {
            slot = (queue->head + queue->count) & 7;
            queue->entries[slot].param1 = param_1;
            queue->entries[slot].flag = 0;
            queue->entries[slot].param2 = param_2;
            queue->count++;
            return 1;
        }
    }

    return 0;
}
