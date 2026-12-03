/* @orig func_0011CCD0 0x0011CCD0 */
#include "ps2types.h"

/*
 * Standard C library FILE structure / __swsetup helper.
 * Prepares a stream for write operations, allocating or resetting buffers
 * and adjusting stream flags and counters.
 */

typedef struct FILE_s {
    u8 *p;             /* 0x00: current position */
    s32 r;             /* 0x04: read count */
    s32 w;             /* 0x08: write count */
    u16 flags;         /* 0x0C: stream flags */
    s16 file;          /* 0x0E: file descriptor */
    u8 *base;          /* 0x10: buffer base */
    s32 size;          /* 0x14: buffer size */
    s32 lbfsize;       /* 0x18: line buffer size */
    u8 pad[0x30 - 0x1C];
    u8 *cleanbuf;      /* 0x30: buffer to clean */
    u8 pad2[0x40 - 0x34];
    u8 lb_buf[0x14];   /* 0x40: tiny line buffer (offset 0x40) */
    void *cookie;      /* 0x54: context / thread data pointer */
} FILE_t;

extern void *_impure_ptr; /* D_001DC34C */

extern void __sinit(void *cookie); /* func_00117D98 */
extern void _free_r(void *reent, void *mem); /* func_00117E28 */
extern void __smakebuf(FILE_t *fp); /* func_001188D8 */

s32 __swsetup(FILE_t *fp) {
    void *ctx = fp->cookie;
    if (ctx == NULL) {
        ctx = _impure_ptr;
        fp->cookie = ctx;
    }

    if (*(s32 *)((u8 *)ctx + 0x38) == 0) {
        __sinit(ctx);
    }

    if ((fp->flags & 0x0008) == 0) {
        if ((fp->flags & 0x0010) == 0) {
            return -1;
        }

        if ((fp->flags & 0x0004) != 0) {
            if (fp->cleanbuf != NULL) {
                if (fp->cleanbuf == fp->lb_buf) {
                    fp->cleanbuf = NULL;
                } else {
                    _free_r(fp->cookie, fp->cleanbuf);
                    fp->cleanbuf = NULL;
                }
            }
            fp->flags &= ~0x0024;
            fp->r = 0;
            fp->p = fp->base;
        }
        fp->flags |= 0x0008;
    }

    if (fp->base == NULL) {
        __smakebuf(fp);
    }

    if ((fp->flags & 0x0001) != 0) {
        fp->w = 0;
        fp->lbfsize = -fp->size;
    } else {
        if ((fp->flags & 0x0002) != 0) {
            fp->w = 0;
        } else {
            fp->w = fp->size;
        }
    }

    return 0;
}
