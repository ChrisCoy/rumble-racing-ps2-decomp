/* @orig func_0011954C 0x0011954C */
#include "ps2types.h"

s32 memcmp(const void *s1, const void *s2, u32 n)
{
    const u8 *a = (const u8 *)s1;
    const u8 *b = (const u8 *)s2;
    while (n != 0u) {
        if (*a != *b) {
            return (s32)*a - (s32)*b;
        }
        a++;
        b++;
        n--;
    }
    return 0;
}
