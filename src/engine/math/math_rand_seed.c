/* @orig func_00127F90 0x00127F90 */
#include "ps2types.h"

extern u32 math_rand_lcg_next(void);

/* Seeds the Park-Miller LCG and populates both 20-word lagged-Fibonacci PRNG tables (g_rand_a/b_table). */
void math_rand_seed(u32 seed) {
    s32 i;
    u32 *table_a = (u32 *)(ps2_gp - 0x14f0);
    u32 *table_b = (u32 *)(ps2_gp - 0x1550);

    GP32(-0x7f88) = seed;
    GP32(-0x1500) = 20;
    GP32(-0x155c) = 20;

    for (i = 0; i < 20; i++) {
        table_a[i] = math_rand_lcg_next();
    }
    for (i = 0; i < 20; i++) {
        table_b[i] = math_rand_lcg_next();
    }
}
