/* @orig func_00127E70 0x00127E70 */
#include "ps2types.h"

/* Lagged-Fibonacci parameters: 20-word state, tap 3 words ahead of the write index. */
enum { RAND_TABLE_SIZE = 20, RAND_LAG = 3 };

extern s32 g_rand_b_index;
extern u32 g_rand_b_table[RAND_TABLE_SIZE];

/**
 * math_rand_next_b - next 32-bit value of random stream B.
 *
 * Same additive lagged-Fibonacci generator as math_rand_next_a (table[i] += table[(i + 3) mod 20],
 * index walking 19 .. 0) but over its own state, g_rand_b_index / g_rand_b_table, so the two
 * streams never influence each other. Seeded race tables (`% 1000`) and effect jitter draw from this one.
 *
 * Side effects: g_rand_b_index, g_rand_b_table[g_rand_b_index].
 * @orig func_00127E70
 */
s32 math_rand_next_b(void)
{
    s32 slot = g_rand_b_index - 1;
    s32 tap = slot + RAND_LAG;
    if (slot < 0) {
        slot = RAND_TABLE_SIZE - 1;
    } else if (tap >= RAND_TABLE_SIZE) {
        tap -= RAND_TABLE_SIZE;
    }
    g_rand_b_index = slot;
    g_rand_b_table[slot] += g_rand_b_table[tap];
    return (s32)g_rand_b_table[slot];
}
