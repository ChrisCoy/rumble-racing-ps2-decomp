/* @orig func_00120330 0x00120330 */
#include "ps2types.h"

/* 128-bit block representing a quadword for 16-byte aligned MMI lq/sq transfers */
typedef struct {
    u64 lo;
    u64 hi;
} Block16;

/**
 * util_mem_copy - Optimized memory copy (memcpy).
 * Inspects the combined alignment of dest, src, and length,
 * then copies using the widest possible transfer size (16, 8, 4, 2, or 1 byte)
 * with an 8-way unrolled primary loop followed by a single-element remainder loop.
 */
void *util_mem_copy(void *dest, const void *src, u32 n) {
    u32 align = (u32)dest | (u32)src | n;

    if ((align & 0xF) == 0) {
        Block16 *d = (Block16 *)dest;
        const Block16 *s = (const Block16 *)src;

        for (n >>= 4; n >= 8; n -= 8) {
            d[0] = s[0];
            d[1] = s[1];
            d[2] = s[2];
            d[3] = s[3];
            d[4] = s[4];
            d[5] = s[5];
            d[6] = s[6];
            d[7] = s[7];
            d += 8;
            s += 8;
        }
        for (; n != 0; n--) {
            *d++ = *s++;
        }
    } else if ((align & 7) == 0) {
        u64 *d = (u64 *)dest;
        const u64 *s = (const u64 *)src;

        for (n >>= 3; n >= 8; n -= 8) {
            d[0] = s[0];
            d[1] = s[1];
            d[2] = s[2];
            d[3] = s[3];
            d[4] = s[4];
            d[5] = s[5];
            d[6] = s[6];
            d[7] = s[7];
            d += 8;
            s += 8;
        }
        for (; n != 0; n--) {
            *d++ = *s++;
        }
    } else if ((align & 3) == 0) {
        u32 *d = (u32 *)dest;
        const u32 *s = (const u32 *)src;

        for (n >>= 2; n >= 8; n -= 8) {
            d[0] = s[0];
            d[1] = s[1];
            d[2] = s[2];
            d[3] = s[3];
            d[4] = s[4];
            d[5] = s[5];
            d[6] = s[6];
            d[7] = s[7];
            d += 8;
            s += 8;
        }
        for (; n != 0; n--) {
            *d++ = *s++;
        }
    } else if ((align & 1) == 0) {
        u16 *d = (u16 *)dest;
        const u16 *s = (const u16 *)src;

        for (n >>= 1; n >= 8; n -= 8) {
            d[0] = s[0];
            d[1] = s[1];
            d[2] = s[2];
            d[3] = s[3];
            d[4] = s[4];
            d[5] = s[5];
            d[6] = s[6];
            d[7] = s[7];
            d += 8;
            s += 8;
        }
        for (; n != 0; n--) {
            *d++ = *s++;
        }
    } else {
        u8 *d = (u8 *)dest;
        const u8 *s = (const u8 *)src;

        for (; n >= 8; n -= 8) {
            d[0] = s[0];
            d[1] = s[1];
            d[2] = s[2];
            d[3] = s[3];
            d[4] = s[4];
            d[5] = s[5];
            d[6] = s[6];
            d[7] = s[7];
            d += 8;
            s += 8;
        }
        for (; n != 0; n--) {
            *d++ = *s++;
        }
    }

    return dest;
}
