/* @orig func_001272C0 0x001272C0 */
#include "ps2types.h"

extern u32 D_001F0180; /* script event timer table pointer */
extern u32 D_001F0184; /* script event timer count */

/* Resets the race script event timer table pointer and count. */
void script_events_init(void)
{
    D_001F0180 = 0;
    D_001F0184 = 0;
}
