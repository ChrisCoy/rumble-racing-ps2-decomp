/* @orig func_00153280 0x00153280 */
#include "ps2types.h"

/* Resets the broadphase physics collision pair count ($gp-0x6F0) to 0. */
void phys_pairs_init(void)
{
    GP32(-0x6f0) = 0;
}
