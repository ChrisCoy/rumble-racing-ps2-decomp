/* @orig func_00164CA0 0x00164CA0 */
#include "ps2types.h"

extern u64 timer_elapsed(s32 slot);

/* Samples COP0 stopwatches 0 and 1 into the 64-bit frame timer globals ($gp+0x9A8 / $gp+0x9A0). */
void race_sample_frame_timers(void)
{
    *(volatile u64 *)(ps2_gp + 0x9A8) = timer_elapsed(0);
    *(volatile u64 *)(ps2_gp + 0x9A0) = timer_elapsed(1);
}
