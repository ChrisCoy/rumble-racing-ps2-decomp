/* @orig func_001186F0 0x001186F0 */
#include "ps2types.h"

/*
 * _fwalk (Metrowerks / newlib libc):
 * Iterates through all open FILE structures linked via struct _glue (at ptr + 0x1d8).
 * For each FILE with non-zero _flags, invokes the callback function (*fn)(fp)
 * and accumulates the bitwise OR of return values.
 */

struct __sFILE {
    u8 _pad[12];
    s16 _flags;
    u8 _pad2[74]; /* sizeof(__sFILE) == 0x58 (88 bytes) */
};

struct _glue {
    struct _glue *_next;
    s32 _niobs;
    struct __sFILE *_iobs;
};

u32 _fwalk(u8 *ptr, s32 (*fn)(struct __sFILE *)) {
    struct _glue *g = (struct _glue *)(ptr + 0x1d8);
    u32 ret = 0;

    for (; g != NULL; g = g->_next) {
        s32 n = g->_niobs - 1;
        if (n >= 0) {
            struct __sFILE *fp = g->_iobs;
            do {
                if (fp->_flags != 0) {
                    ret |= (u32)fn(fp);
                }
                fp++;
            } while (--n >= 0);
        }
    }

    return ret;
}
