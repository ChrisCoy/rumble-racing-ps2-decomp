/* @orig func_0010ECE8 0x0010ECE8 */
#include "ps2types.h"
/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")


extern void strcpy(u8 *dst, const u8 *src);
extern const u8 *D_001DBFA8[];
extern u8 D_001E66B0;

/* scePadStateIntToStr: converts a pad state integer to its string representation. */
void scePadStateIntToStr(u32 state, u8 *buf) {
    if (state < 8) {
        strcpy(buf, D_001DBFA8[state]);
    } else {
        *buf = D_001E66B0;
    }
}
