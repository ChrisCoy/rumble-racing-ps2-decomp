/* @orig func_001272D0 0x001272D0 */
#include "ps2types.h"

extern u32 D_001F0180; /* script event timer table pointer */
extern u32 D_001F0184; /* script event timer count */

/* Clears the race script event timer table pointer and count on mode shutdown. */
void script_events_shutdown(void)
{
    D_001F0180 = 0;
    D_001F0184 = 0;
}
