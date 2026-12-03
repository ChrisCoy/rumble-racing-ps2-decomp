/* @orig func_00109810 0x00109810 */
#include "ps2types.h"
/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")


extern u32 D_001DBF60;
extern s32 sceTtyInit(void);

s32 sceTty_reset_and_init(void)
{
    D_001DBF60 = 0;
    return sceTtyInit();
}
