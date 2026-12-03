/* @orig func_0010A628 0x0010A628 */
#include "ps2types.h"

extern s32 Deci2Call(s32 cmd, s32 *param);

/*
 * Locks a DECI2EX socket by invoking Deci2Call (func_001097D0) with command -8.
 */
s32 sceDeci2ExLock(s32 socket)
{
    s32 arg = socket;

    return Deci2Call(-8, &arg);
}
