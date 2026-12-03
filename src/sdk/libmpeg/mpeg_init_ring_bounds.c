/* @orig func_001077B8 0x001077B8 */
#include "ps2types.h"

/* Initializes a 4-word array/struct with val1 at indices 0, 2, 3 and val2 at index 1. */
void mpeg_init_ring_bounds(u32 *dst, u32 val1, u32 val2) {
    dst[3] = val1;
    dst[1] = val2;
    dst[0] = val1;
    dst[2] = val1;
}
