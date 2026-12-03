#include "ps2types.h"

/*
 * ai_cnet_sys_init (@orig func_0017E160)
 *
 * Clears the loaded AI Cnet table count (D_001F28F0, gp+0x1200) to 0.
 */
void ai_cnet_sys_init(void)
{
    GP32(0x1200) = 0;
}
