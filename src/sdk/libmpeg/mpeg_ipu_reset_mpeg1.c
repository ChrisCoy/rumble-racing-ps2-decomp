/* @orig func_00107D28 0x00107D28 */
#include "ps2types.h"
/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")


extern u32 D_001DBEB0;
extern void _ipuSetMPEG1(s32 mpeg1);

void mpeg_ipu_reset_mpeg1(void)
{
    D_001DBEB0 = 0;
    _ipuSetMPEG1(1);
}
