/* @orig func_00103CA8 0x00103CA8 */
#include "ps2types.h"

/* Set the MPEG1 mode bit (bit 23) in the IPU_CTRL register (0x10002010). */
void _ipuSetMPEG1(s32 mpeg1)
{
    volatile u32 *ipu_ctrl = (volatile u32 *)0x10002010;
    u32 val = *ipu_ctrl;
    *ipu_ctrl = (val & 0xff7fffffU) | ((u32)mpeg1 << 23);
}
