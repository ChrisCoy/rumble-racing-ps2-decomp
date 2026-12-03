/* @orig func_0011AE00 0x0011AE00 */
#include "ps2types.h"

__attribute__((optimize("no-tree-loop-distribute-patterns")))
s32 strcmp(const char *s1, const char *s2)
{
    const u8 *a = (const u8 *)s1;
    const u8 *b = (const u8 *)s2;
    while (*a != 0u && *a == *b) {
        a++;
        b++;
    }
    return (s32)*a - (s32)*b;
}
