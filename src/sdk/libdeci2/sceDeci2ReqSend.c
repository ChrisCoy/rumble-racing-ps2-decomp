/* @orig func_0010A530 0x0010A530 */
#include "ps2types.h"

extern s32 Deci2Call(s32 cmd, void *param);

/*
 * sceDeci2ReqSend: Requests DECI2 to send data on the given socket.
 */
s32 sceDeci2ReqSend(s32 socket, s32 code) {
    s32 params[2];

    params[0] = socket;
    params[1] = (s8)code;
    return Deci2Call(3, params);
}
