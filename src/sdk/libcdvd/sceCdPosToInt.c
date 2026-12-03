/* @orig func_0010FE20 0x0010FE20 */
#include "ps2types.h"

s32 sceCdPosToInt(const u8 *msf)
{
    s32 m = ((msf[0] >> 4) * 10) + (msf[0] & 0xf);
    s32 s = ((msf[1] >> 4) * 10) + (msf[1] & 0xf);
    s32 f = ((msf[2] >> 4) * 10) + (msf[2] & 0xf);
    return ((m * 60 + s) * 75 + f) - 150;
}
