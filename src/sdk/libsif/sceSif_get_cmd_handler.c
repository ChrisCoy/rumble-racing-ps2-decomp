/* @orig func_0010B630 0x0010B630 */
#include "ps2types.h"

extern u32 D_001F7640[];

/* Returns the 32-bit value at index in table D_001F7640. */
u32 sceSif_get_cmd_handler(s32 index)
{
    return D_001F7640[index];
}
