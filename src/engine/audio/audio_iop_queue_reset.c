/* @orig func_001B6770 0x001B6770 */
#include "ps2types.h"
#include "engine/audio/audio_iop.h"

extern AudioIopJob D_001F4800[AUDIO_IOP_QUEUE_LEN]; /* outgoing transfer queue */
extern AudioIopJob D_001F4080[AUDIO_IOP_QUEUE_LEN]; /* reply ACK packet table */
extern u32 D_001F4010;
extern u32 D_001F4014;
extern u32 D_001F4018;
extern u32 D_001F404C;
extern u32 D_001F4050;

/* Resets all 8 outgoing and reply audio IOP queue slots and zeroes the queue cursors. */
void audio_iop_queue_reset(void) {
    AudioIopJob *tx = D_001F4800;
    AudioIopJob *rx = D_001F4080;
    u8 i = 0;

    while ((u8)i < AUDIO_IOP_QUEUE_LEN) {
        tx->status = AUDIO_IOP_JOB_FREE;
        tx->slot_id = i;
        rx->slot_id = i;
        i = (u8)(i + 1);
        tx++;
        rx++;
    }

    D_001F4010 = 0;
    D_001F4018 = 0;
    D_001F4014 = 0;
    D_001F4050 = 0;
    D_001F404C = 0;
}
