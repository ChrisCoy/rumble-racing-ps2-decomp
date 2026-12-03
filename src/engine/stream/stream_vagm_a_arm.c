/* @orig func_00126680 0x00126680 */
#include "ps2types.h"

extern u8 D_001EF768; /* VAGM ring A state */

/**
 * stream_vagm_a_arm - arm VAGM ring A (D_001EF768 = 3).
 *
 * Caller: func_001B9420.
 * @orig func_00126680
 */
void stream_vagm_a_arm(void)
{
    D_001EF768 = 3;
}
