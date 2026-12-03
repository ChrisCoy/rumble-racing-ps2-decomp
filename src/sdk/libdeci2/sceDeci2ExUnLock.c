/* @orig func_0010A650 0x0010A650 */
#include "ps2types.h"

extern s32 Deci2Call(s32 cmd, void *param);

/*
 * sceDeci2ExUnLock: unlocks a DECI2EX socket by issuing Deci2Call(-9, &sock).
 */
s32 sceDeci2ExUnLock(s32 sock)
{
    return Deci2Call(-9, &sock);
}
