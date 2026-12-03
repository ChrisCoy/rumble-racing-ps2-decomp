/* @orig func_0010A4C0 0x0010A4C0 */
#include "ps2types.h"

extern s32 Deci2Call(s32 op, void* args);
extern u8 D_001F6FA0[];

typedef struct {
    u32 protocol;
    void* opt;
    void* handler;
    u32 addr;
} Deci2OpenArgs;

/* Opens a DECI2 communication channel via Deci2Call(1, ...). */
s32 sceDeci2Open(u32 protocol, void* opt, void* handler) {
    Deci2OpenArgs args;

    args.protocol = protocol & 0xFFFFU;
    args.opt = opt;
    args.handler = handler;
    args.addr = (u32)D_001F6FA0 | 0x20000000U;

    return Deci2Call(1, &args);
}
