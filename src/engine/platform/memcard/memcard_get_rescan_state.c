/* @orig func_001C4C90 0x001C4C90 */
#include "ps2types.h"

extern u32 D_0024541C; /* memory card rescan state */

/* Returns the current memory card rescan state (D_0024541C). */
u32 memcard_get_rescan_state(void)
{
    return D_0024541C;
}
