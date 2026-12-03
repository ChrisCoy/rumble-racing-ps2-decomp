/* @orig func_0010B9B0 0x0010B9B0 */
#include "ps2types.h"

extern u32 D_001F7524;
extern u32 D_001F752C;

void sceSifRemoveCmdHandler(s32 idx)
{
    u32 base = (idx >= 0) ? D_001F752C : D_001F7524;
    *(u32 *)(base + ((u32)idx << 3)) = 0;
}
