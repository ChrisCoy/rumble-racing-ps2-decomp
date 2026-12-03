/* @orig func_0016D6E0 0x0016D6E0 */
#include "ps2types.h"

extern s32 D_001F25FC;  /* number of sector buckets */
extern u32 *D_001F2600; /* sector bucket array */

/* Zeroes all D_001F25FC sector bucket heads in the actor collision grid and returns the array. */
u32 *actor_grid_clear(void) {
    s32 count = D_001F25FC;
    u32 *ptr = D_001F2600;
    while (count != 0) {
        *ptr++ = 0;
        count--;
    }
    return D_001F2600;
}
