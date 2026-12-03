/* @orig func_0010ABF8 0x0010ABF8 */
#include "ps2types.h"

/*
 * deci2Putchar: Buffers characters for DECI2 output until the buffer is full
 * (0x7e bytes) or a newline ('\n' / 0x0a) is encountered, then flushes via func_0010A678.
 */

extern s32 D_001DBF6C;
extern u8 D_001F73C0[];
extern void kputs(u8 *buf);

void deci2Putchar(s32 c) {
    s32 count = D_001DBF6C;

    if (count >= 0x7e) {
        D_001DBF6C = 0;
        D_001F73C0[0x7f] = 0;
        kputs(D_001F73C0);
        count = D_001DBF6C;
    }

    if (c == '\n') {
        D_001DBF6C = 0;
        D_001F73C0[count] = (u8)c;
        D_001F73C0[count + 1] = 0;
        kputs(D_001F73C0);
    } else {
        D_001DBF6C = count + 1;
        D_001F73C0[count] = (u8)c;
    }
}
