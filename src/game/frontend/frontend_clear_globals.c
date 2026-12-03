/* @orig func_00182FE0 0x00182FE0 */
#include "ps2types.h"

extern u32 D_001F28F4;
extern u32 D_001F28F8;

/**
 * Clears the two frontend global state words D_001F28F4 and D_001F28F8.
 *
 * @orig func_00182FE0
 */
void frontend_clear_globals(void)
{
    D_001F28F4 = 0;
    D_001F28F8 = 0;
}
