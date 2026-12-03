/* @orig func_00112238 0x00112238 */
#include "ps2types.h"

extern volatile s32 D_001DC030;
extern u8 D_001DC040[];
extern s32 sceCdStream(s32 a0, s32 a1, s32 a2, s32 a3, void *a4);

s32 sceCdStStop(void)
{
    D_001DC030 = 0;
    return sceCdStream(0, 0, 0, 3, D_001DC040);
}
