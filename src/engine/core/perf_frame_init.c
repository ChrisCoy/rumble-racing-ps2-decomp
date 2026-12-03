#include "ps2types.h"

struct FramePerfTracker {
    u32 last_count;   /* 0x00 */
    u32 index;        /* 0x04 */
    u32 samples[16];  /* 0x08 */
    u32 total;        /* 0x48 */
    u32 average;      /* 0x4c */
};

extern struct FramePerfTracker D_001F4AD0;

#define PERF_DEFAULT_FRAME_CYCLES 0x0025899C
#define PERF_DEFAULT_AVG          50

/*
 * perf_frame_init (@orig func_001BE350)
 *
 * Seeds all 16 frame-cycle rolling samples with ~1/60s EE cycles, sets the
 * rolling total to 16 * sample, resets the ring index, and seeds average=50.
 */
void perf_frame_init(void)
{
    struct FramePerfTracker *tracker = &D_001F4AD0;
    s32 i;

    for (i = 0; i < 16; i += 2) {
        tracker->samples[i] = PERF_DEFAULT_FRAME_CYCLES;
        tracker->samples[i + 1] = PERF_DEFAULT_FRAME_CYCLES;
    }
    tracker->total = tracker->samples[0] << 4;
    tracker->index = 0;
    tracker->average = PERF_DEFAULT_AVG;
}
