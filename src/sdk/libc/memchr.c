/* @orig func_0011946C 0x0011946C */
#include "ps2types.h"

void *memchr(const void *s, s32 c, u32 n)
{
    const u8 *p = (const u8 *)s;
    u8 target = (u8)c;
    while (n != 0u) {
        if (*p == target) {
            return (void *)p;
        }
        p++;
        n--;
    }
    return NULL;
}
