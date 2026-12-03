/* @orig func_001C2F50 0x001C2F50 */
#include "ps2types.h"

/* Initializes the global debris list head ($gp+0x34A4) to NULL. */
void debris_sys_init(void)
{
    GP32(0x34a4) = 0;
}
