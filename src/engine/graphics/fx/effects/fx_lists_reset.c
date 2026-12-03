/* @orig func_00134A40 0x00134A40 */
#include "ps2types.h"

extern u32 D_001F0F10; /* active FX emitter list head */
extern u32 D_001F0F14; /* active FX object list head */

/* Clears both the 3D FX object and emitter list heads. */
void fx_lists_reset(void)
{
    D_001F0F14 = 0;
    D_001F0F10 = 0;
}
