/* @orig func_0012C460 0x0012C460 */
#include "ps2types.h"
/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")


extern s32 sceGsSyncPath(s32 mode);

void RR_GsSyncPathZero(void)
{
    sceGsSyncPath(0);
}
