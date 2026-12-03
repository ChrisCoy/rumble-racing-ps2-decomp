/* @orig func_0010ACA8 0x0010ACA8 */
#include "ps2types.h"
/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")


extern s32 kputchar(s32 ch);

/* Writes a character to the serial port, translating '\n' to "\r\n". */
s32 serialPutchar(s32 ch) {
    if (ch == '\n') {
        kputchar('\r');
        return kputchar('\n');
    }
    return kputchar(ch);
}
