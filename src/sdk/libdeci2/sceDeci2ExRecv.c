/* @orig func_0010A588 0x0010A588 */
#include "ps2types.h"

extern s32 Deci2Call(s32 op, void *args);

struct Deci2ExRecvArgs {
    s32 socket;
    void *buf;
    u32 len;
};

/* sceDeci2ExRecv: forwards receive parameters to Deci2Call(-5, &args). */
s32 sceDeci2ExRecv(s32 socket, void *buf, u32 len) {
    struct Deci2ExRecvArgs args;

    args.socket = socket;
    args.buf = buf;
    args.len = len & 0xffff;
    return Deci2Call(-5, &args);
}
