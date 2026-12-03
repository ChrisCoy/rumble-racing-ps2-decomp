/* @orig func_0010BCB0 0x0010BCB0 */
#include "ps2types.h"

/*
 * Write back the D-cache lines covering [addr, addr + size) (sceSifWriteBackDCache): `cache 0x18` (Hit Writeback
 * Invalidate) on every 64-byte line, the remainder (lines % 8) one at a time, then eight lines per pass. The loops
 * and the cache ops (__builtin_mips_cache) are C; only `sync` is inline asm. The original never touches $v0 / $v1 / $a0 / $a1
 * (several callers declare an s32 result and read the caller's $v0 back), so they stay pinned and untouched.
 */
#define SYNC() __asm__ volatile("sync" ::: "memory") /* no builtin: __sync_synchronize() emits nothing on r5900 */
#define WB1(p) do { SYNC(); __builtin_mips_cache(0x18, (void *)(p)); SYNC(); } while (0)
#define WB8(p)                                                                                        \
    do {                                                                                              \
        SYNC();                                                                                       \
        __builtin_mips_cache(0x18, (void *)(p)); SYNC(); __builtin_mips_cache(0x18, (void *)((p) + 64)); SYNC(); \
        __builtin_mips_cache(0x18, (void *)((p) + 128)); SYNC(); __builtin_mips_cache(0x18, (void *)((p) + 192)); SYNC(); \
        __builtin_mips_cache(0x18, (void *)((p) + 256)); SYNC(); __builtin_mips_cache(0x18, (void *)((p) + 320)); SYNC(); \
        __builtin_mips_cache(0x18, (void *)((p) + 384)); SYNC(); __builtin_mips_cache(0x18, (void *)((p) + 448)); SYNC(); \
    } while (0)

void sceSifWriteBackDCache(void *buf, s32 size)
{
    register u32 v0 __asm__("$2");
    register u32 v1 __asm__("$3");
    register u32 a0 __asm__("$4");
    register s32 a1 __asm__("$5");
    u32 p, n, rem, blocks;

    (void)buf;
    (void)size;
    __asm__ volatile("" : "=r"(v0), "=r"(v1), "=r"(a0), "=r"(a1));
    if (a1 > 0) {
        p = a0 & 0xFFFFFFC0U;
        n = ((((a0 + (u32)a1) - 1) & 0xFFFFFFC0U) - p) >> 6;
        n = n + 1;
        rem = n & 7;
        blocks = n >> 3;
        while (rem != 0) {
            WB1(p);
            rem--;
            p += 64;
        }
        while (blocks != 0) {
            blocks--;
            WB8(p);
            p += 512;
        }
    }
    __asm__ volatile("" :: "r"(v0), "r"(v1), "r"(a0), "r"(a1));
}
