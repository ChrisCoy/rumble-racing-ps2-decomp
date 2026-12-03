/* @orig func_00128020 0x00128020 */
#include "ps2types.h"

/* Sibling-call tail jump matches the original frameless j math_rand_seed. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void math_rand_seed(u32 seed); /* func_00127F10 */

/*
 * math_rand_sys_init (@orig func_00128020)
 *
 * Seeds the game PRNG subsystem during game_mode_init.
 */
void math_rand_sys_init(u32 seed)
{
    math_rand_seed(seed);
}
