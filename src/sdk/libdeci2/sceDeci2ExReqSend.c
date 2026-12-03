/* @orig func_0010A5F8 0x0010A5F8 */
#include "ps2types.h"

extern s32 Deci2Call(s32 cmd, s32 *args);

/* Sends a DECI2 exchange request for the given socket and protocol. */
s32 sceDeci2ExReqSend(s32 socket, s8 proto) {
    s32 args[2];

    args[0] = socket;
    args[1] = proto;
    return Deci2Call(-7, args);
}
