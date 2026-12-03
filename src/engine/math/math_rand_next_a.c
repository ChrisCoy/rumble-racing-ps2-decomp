/* @orig func_00127ED0 0x00127ED0 */
#include "ps2types.h"

/* Lagged-Fibonacci parameters: 20-word state, tap 3 words ahead of the write index. */
enum { RAND_TABLE_SIZE = 20, RAND_LAG = 3 };

extern s32 g_rand_a_index;
extern u32 g_rand_a_table[RAND_TABLE_SIZE];

/**
 * math_rand_next_a - next 32-bit value of random stream A.
 *
 * Additive lagged-Fibonacci generator over a 20-word table. The write index walks
 * downwards (19 .. 0, then wraps back to 19); every call does
 *     table[i] += table[(i + 3) mod 20]
 * and returns the new table[i]. There is no separate seeding call here: the table is
 * filled elsewhere.
 *
 * Callers use the result as `% N` (probability rolls, picking an entry) or keep the low
 * 23 bits as a float mantissa, `((r & 0x7FFFFF) | 0x3F800000) - 1.0f`, for a value in [0, 1).
 * math_rand_next_b is the same algorithm over g_rand_b_*; the two streams share no state.
 *
 * Side effects: g_rand_a_index, g_rand_a_table[g_rand_a_index].
 * @orig func_00127ED0
 */
s32 math_rand_next_a(void)
{
    s32 slot = g_rand_a_index - 1;
    s32 tap = slot + RAND_LAG;
    if (slot < 0) {
        slot = RAND_TABLE_SIZE - 1;
    } else if (tap >= RAND_TABLE_SIZE) {
        tap -= RAND_TABLE_SIZE;
    }
    g_rand_a_index = slot;
    g_rand_a_table[slot] += g_rand_a_table[tap];
    return (s32)g_rand_a_table[slot];
}
