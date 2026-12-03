/* @orig func_00160170 0x00160170 */
#include "ps2types.h"

extern u32 D_001F1EB4; /* active track world handle */

/* Returns the active track world pointer (D_001F1EB4). */
u32 track_get_world(void)
{
    return D_001F1EB4;
}
