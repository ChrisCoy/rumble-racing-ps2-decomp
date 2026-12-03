#include "ps2types.h"

/*
 * perf_frame_begin (@orig func_001BE2A0)
 *
 * Captures the EE COP0 Count register ($9) as the frame start timestamp
 * in D_001F4AD0 (gp+0x33e0).
 */
void perf_frame_begin(void)
{
    GP32(0x33e0) = ps2_mfc0_count();
}
