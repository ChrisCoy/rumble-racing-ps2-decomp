/* @orig func_0010CC88 0x0010CC88 */
#include "ps2types.h"
void *new_iob(void) {
    u8 *p = (u8 *)0x001F9C10u;
    u8 *end = p + 256;
    ps2_di();
    while (p < end) {
        if (*(u32 *)(p + 4) == 0) {
            *(u32 *)(p + 4) = 0x10000000u;
            ps2_ei();
            return p;
        }
        p += 16;
    }
    ps2_ei();
    return (void *)0;
}
