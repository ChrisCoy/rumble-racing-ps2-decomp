/* @orig func_00127F30 0x00127F30 */
#include "ps2types.h"

/* Advances the Park-Miller LCG (multiplier 16807, modulus 2^31-1) stored at $gp-0x7F88. */
s32 math_rand_lcg_next(void) {
    u32 seed = GP32(-0x7f88);
    u32 high = seed >> 16;
    u32 low = seed & 0xffff;
    u32 prod_high = high * 0x41a7;
    u32 prod_low = low * 0x41a7;
    u32 next = ((prod_high & 0x7fff) << 16) + prod_low + (prod_high >> 15);
    s32 snext = (s32)next;
    if (snext < 0) {
        snext += 0x80000001;
    }
    GP32(-0x7f88) = (u32)snext;
    return snext;
}
