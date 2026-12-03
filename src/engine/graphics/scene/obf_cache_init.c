/* @orig func_0012C7D0 0x0012C7D0 */
#include "ps2types.h"

/* func_0012C7D0(buf): clears the u32 at buf+0x440, zeroes bytes buf[0..0x3F]
 * (two at a time), then writes -1 to buf+0x40+i*0x20 and buf+0x50+i*0x20 for
 * i = 0..31.  The original reads only $a0; the counters ($a1/$a2) are cleared
 * internally with `por $a1/$a2, $zero, $zero`. */
void obf_cache_init(void *buf) {
    u8 *base = (u8 *)buf;
    s32 i;

    *(u32 *)(base + 0x440) = 0;
    i = 0;
    do {
        u8 *p = base + i;
        p[0] = 0;
        i += 2;
        p[1] = 0;
    } while (i < 0x40);

    i = 0;
    do {
        i += 2;
        *(s32 *)(base + 0x40) = -1;
        *(s32 *)(base + 0x50) = -1;
        base += 0x20;
    } while (i < 0x40);
}
