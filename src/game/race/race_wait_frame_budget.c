/* @orig func_00164CD0 0x00164CD0 */
#include "ps2types.h"

extern void race_sample_frame_timers(void);
extern s64 D_000009A8; /* current frame ticks ($gp+0x9A8) */
extern s64 D_000009B8; /* previous frame ticks ($gp+0x9B8) */

/* Busy-waits sampling the frame timers until the frame elapsed budget reaches 20.02002 units. */
void race_wait_frame_budget(void) {
    do {
        race_sample_frame_timers();
    } while ((f32)(s32)((f32)(u32)((s32)(D_000009A8 - D_000009B8)) * 0x1.1111120000000p-18f + 0.5f) < 20.02002f);
}
