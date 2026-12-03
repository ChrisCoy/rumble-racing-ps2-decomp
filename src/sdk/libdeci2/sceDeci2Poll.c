/* @orig func_0010A560 0x0010A560 */
#include "ps2types.h"

extern s32 Deci2Call(s32 cmd, void *args);

/* Polls a DECI2 socket via sceDeci2Call(4, &arg). */
s32 sceDeci2Poll(s32 socket) {
    s32 arg = socket;

    return Deci2Call(4, &arg);
}
