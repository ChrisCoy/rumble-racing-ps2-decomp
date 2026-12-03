/* @orig func_001B6720 0x001B6720 */
#include "ps2types.h"
#include "engine/audio/audio_iop.h"

extern AudioIopJob D_001F4800[];
extern s32 D_001F4054; /* IOP heap base address */
extern u32 D_001F404C; /* active base-buffer byte count */
extern s32 D_001F4010; /* active job count */

/* Releases a completed in-flight audio IOP job slot and decrements the active job count. */
void audio_iop_release_slot(u32 slot_idx)
{
    AudioIopJob *job = &D_001F4800[slot_idx & 0xff];

    if (job->status == AUDIO_IOP_JOB_IN_FLIGHT) {
        if (job->iop_addr == D_001F4054) {
            D_001F404C = 0;
        }
        job->status = AUDIO_IOP_JOB_FREE;
        D_001F4010--;
    }
}
