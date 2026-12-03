/* @orig func_001165B8 0x001165B8 */
#include "ps2types.h"

/* Callee declarations */
extern void *_malloc_r(void *reent, u32 nbytes); /* _malloc_r */
extern void *memset(void *ptr, s32 val, ...);  /* memset or similar bzero/memset_r */

/**
 * func_001165B8 - _calloc_r implementation.
 *
 * Allocates n elements of given size via malloc_r (func_00118CB8).
 * If the allocated chunk is small (< 0x25 / 37 bytes usable payload),
 * it zeroes the memory using unrolled 32-bit stores.
 * Otherwise, it calls memset / bzero (func_00119794) to clear the buffer.
 */
void *_calloc_r(void *reent, u32 n, u32 size) {
    void *ptr;
    u32 *p;
    u32 sz;

    ptr = _malloc_r(reent, n * size);
    if (ptr == NULL) {
        return NULL;
    }

    p = (u32 *)ptr;
    /* Chunk header precedes returned pointer; get actual allocated size */
    sz = (p[-1] & ~3U) - 4;

    if (sz < 0x25) {
        u32 *dst = p;

        if (sz >= 0x14) {
            p[0] = 0;
            p[1] = 0;
            dst = p + 2;

            if (sz >= 0x1C) {
                p[2] = 0;
                p[3] = 0;
                dst = p + 4;

                if (sz >= 0x24) {
                    p[4] = 0;
                    p[5] = 0;
                    dst = p + 6;
                }
            }
        }

        dst[0] = 0;
        dst[1] = 0;
        dst[2] = 0;
    } else {
        memset(ptr, 0, sz);
    }

    return ptr;
}
