/* @orig func_0010A5C0 0x0010A5C0 */
#include "ps2types.h"

extern s32 Deci2Call(s32 cmd, void *param);

/* Sends data over a DECI2 extended socket via Deci2Call(-6). */
s32 sceDeci2ExSend(s32 s, void *buf, u16 len) {
    u32 param[3];

    param[0] = (u32)s;
    param[1] = (u32)buf;
    param[2] = len;

    return Deci2Call(-6, param);
}
