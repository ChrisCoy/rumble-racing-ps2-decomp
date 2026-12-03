/* @orig func_00125300 0x00125300 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 audio_get_speech_enabled(void); /* func_001AC610 */
extern s32 stream_voice_enqueue(u16 param_1, u32 param_2, s32 param_3); /* func_00125200 */
extern void stream_speech_abort(void); /* func_001259C0 */

/*
 * Forward declaration of target function
 */
void stream_voice_enqueue_interrupt(s16 arg0, s32 arg1);

/*
 * Global variables at specific gp-relative offsets (resolved at link time)
 * gp = 0x001f16f0 (typical for SLUS_201.74):
 * -0x1d14($gp) = 0x001EF9DC
 *  0xaf4($gp)  = 0x001F21E4
 * -0x1d10($gp) = 0x001EF9E0
 * -0x1d2c($gp) = 0x001EF9C4
 * -0x1d34($gp) = 0x001EF9BC
 */
extern s32 D_001EF9DC;
extern u8  D_001F21E4;
extern u8  D_001EF9C4;
extern u8  D_001EF9BC;

struct QueueEntry {
    s16 field_34;
    u8  field_36;
    u8  pad37;
    s32 field_38;
    s32 field_3C;
};

struct QueueChannel {
    u8  pad0[0x30];
    s16 count;          /* offset 0x30 */
    s16 head;           /* offset 0x32 */
    struct QueueEntry entries[8]; /* each entry stride is 12 (0xC) bytes: 0x34..0x93 */
    u8  pad94[0xD8 - 0x94];
};
_Static_assert(sizeof(struct QueueEntry) == 0xC, "QueueEntry size");
_Static_assert(sizeof(struct QueueChannel) == 0xD8, "QueueChannel size");

extern struct QueueChannel D_001EF9E0[];

/*
 * func_00125300
 *
 * Enqueues an event / sound entry into a channel queue if conditions are met.
 * Handles circular ring buffer indexing of 8 entries (wraps to 7 when decrementing below 0).
 */
void stream_voice_enqueue_interrupt(s16 arg0, s32 arg1)
{
    /* Stride calculation for D_001EF9DC:
     * sll a1, a2, 3   -> 8 * a2
     * addu a2, a1, a2 -> 9 * a2
     * sll a1, a2, 2   -> 36 * a2
     * subu a1, a1, a2 -> 27 * a2
     * sll a1, a1, 3   -> 216 * a2 (0xD8 bytes per channel)
     */
    struct QueueChannel *channel = (struct QueueChannel *)((u8 *)D_001EF9E0 + (D_001EF9DC * 216));

    if (D_001F21E4 < 5) {
        if (audio_get_speech_enabled() != 0) {
            if ((channel->count <= 0) && ((D_001EF9C4 & 0x70) == 0)) {
                stream_voice_enqueue(arg0, arg1, 0);
            } else {
                if ((D_001EF9C4 & 0x40) != 0) {
                    D_001EF9BC = 1;
                } else {
                    stream_speech_abort();
                }

                s32 nextIndex = channel->head - 1;
                if (nextIndex < 0) {
                    nextIndex = 7;
                }

                /* In assembly:
                 * *(s16*)(s0 + nextIndex * 12 + 0x34) = arg0
                 * *(u8* )(s0 + nextIndex * 12 + 0x36) = 0
                 * *(s32*)(s0 + nextIndex * 12 + 0x3C) = arg1
                 */
                channel->entries[nextIndex].field_34 = arg0;
                channel->entries[nextIndex].field_36 = 0;
                channel->entries[nextIndex].field_3C = arg1;

                channel->head = (s16)nextIndex;

                if (channel->count < 8) {
                    channel->count++;
                }
            }
        }
    }
}
