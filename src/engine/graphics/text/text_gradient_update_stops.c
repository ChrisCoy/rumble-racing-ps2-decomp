/* @orig func_0012B0B0 0x0012B0B0 */
#include "ps2types.h"

/* Computes reciprocal differences for 3 consecutive 3-float intervals starting at offset 0x10. */
void text_gradient_update_stops(u8 *base) {
    volatile f32 *p = (volatile f32 *)(base + 0x10);
    s32 i = 0;

    do {
        p[2] = 1.0f / (p[3] - p[0]);
        p += 3;
        i++;
    } while (i < 3);
}
