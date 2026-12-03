/* @orig func_0010A508 0x0010A508 */
#include "ps2types.h"

extern s32 Deci2Call(s32 cmd, s32 *args);

/* Closes a DECI2 socket by forwarding its descriptor to Deci2Call(2, &arg). */
s32 sceDeci2Close(s32 sock) {
    s32 arg = sock;

    return Deci2Call(2, &arg);
}
