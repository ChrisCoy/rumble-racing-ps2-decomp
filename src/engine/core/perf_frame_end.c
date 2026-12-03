#include "ps2types.h"

static inline u64 ps2_multu(u32 a, u32 b)
{
    return (u64)a * (u64)b;
}

/* 16-sample rolling frame-cycle tracker at D_001F4AD0 (gp+0x33e0). */
struct FramePerfTracker {
    u32 last_count;   /* 0x00 */
    u32 index;        /* 0x04 */
    u32 samples[16];  /* 0x08 */
    u32 total;        /* 0x48 */
    u32 average;      /* 0x4c */
};

extern struct FramePerfTracker D_001F4AD0;

/*
 * perf_frame_end (@orig func_001BE2B0)
 *
 * Computes elapsed COP0 Count cycles since perf_frame_begin, updates the
 * 16-sample rolling sum, and computes the scaled average via fixed-point
 * reciprocal multiply (0x154FDF9F * total >> 48).
 */
void perf_frame_end(void)
{
    u32 count;
    u32 elapsed;
    u32 prev;
    u32 idx;
    s32 delta;

    __asm__ volatile("mfc0 %0, $9" : "=r"(count));

    prev = D_001F4AD0.last_count;
    if (prev < count) {
        elapsed = count - prev;
    } else {
        elapsed = ~(prev - count) + 1;
    }

    idx = D_001F4AD0.index;
    delta = (s32)(elapsed - D_001F4AD0.samples[idx]);
    D_001F4AD0.total += delta;

    idx = D_001F4AD0.index;
    D_001F4AD0.samples[idx] = elapsed;

    idx = D_001F4AD0.index;
    D_001F4AD0.index = (idx + 1) & 0xF;

    D_001F4AD0.average = (u32)(ps2_multu(0x154FDF9F, D_001F4AD0.total) >> 32) >> 16;
}
