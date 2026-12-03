/* @orig func_0010E058 0x0010E058 */
#include "ps2types.h"

extern void _sceSifLoadElfPart(u32 a0, u32 a1, u32 a2, s32 a3);

/*
 * Calls func_0010DF50 passing through arguments a0-a2 with a3 set to 1.
 */
void sceSifLoadElfPart(u32 a0, u32 a1, u32 a2)
{
    _sceSifLoadElfPart(a0, a1, a2, 1);
}
