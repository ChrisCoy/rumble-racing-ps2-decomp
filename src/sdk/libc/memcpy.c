/* @orig func_001195E0 0x001195E0 */
#include "ps2types.h"

__attribute__((optimize("no-tree-loop-distribute-patterns")))
void *memcpy(void *dest, const void *src, u32 n)
{
    u8 *d = (u8 *)dest;
    const u8 *s = (const u8 *)src;
    if (n >= 8u && (((u32)d | (u32)s) & 7u) == 0u) {
        while (n >= 8u) {
            *(u64 *)d = *(const u64 *)s;
            d += 8;
            s += 8;
            n -= 8u;
        }
    }
    while (n != 0u) {
        *d++ = *s++;
        n--;
    }
    return dest;
}
