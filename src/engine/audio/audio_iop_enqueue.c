/* @orig func_001B62C0 0x001B62C0 */
#include "ps2types.h"
#include "engine/audio/audio_iop.h"

extern volatile s32 D_001F4024;    /* audio IOP bridge ready flag */
extern volatile s32 D_001F4010;    /* active job count (0..8) */
extern volatile s32 D_001F4014;    /* ring search/write cursor */
extern AudioIopJob D_001F4800[];   /* 8-slot EE->IOP transfer queue */

extern void audio_iop_pump_queue(s32 is_interrupt);

/* Enqueues a transfer job into the 8-slot audio IOP queue and kicks dispatch if previously idle. */
s32 audio_iop_enqueue(u8 kind, u32 src_addr, u32 size, s32 is_interrupt, u8 sub_arg) {
    s32 i;
    AudioIopJob *job;

    if (D_001F4024 == 0) {
        return 1;
    }

    while (D_001F4010 == AUDIO_IOP_QUEUE_LEN) {
    }

    if (D_001F4010 == AUDIO_IOP_QUEUE_LEN) {
        return 1;
    }

    job = &D_001F4800[D_001F4014];
    for (i = 0; i < AUDIO_IOP_QUEUE_LEN; i++) {
        D_001F4014++;
        if (D_001F4014 == AUDIO_IOP_QUEUE_LEN) {
            D_001F4014 = 0;
        }

        if (job->status == AUDIO_IOP_JOB_FREE) {
            break;
        }

        if (D_001F4014 == 0) {
            job = &D_001F4800[0];
        } else {
            job++;
        }
    }

    if (i == AUDIO_IOP_QUEUE_LEN) {
        return 1;
    }

    job->src_addr = src_addr;
    job->size = size;
    job->flags = 0;
    job->kind = kind;
    job->sub_arg = sub_arg;
    job->status = AUDIO_IOP_JOB_QUEUED;

    D_001F4010++;
    if (D_001F4010 == 1) {
        audio_iop_pump_queue(is_interrupt);
    }

    return 0;
}
