/* @orig func_0011AB98 0x0011AB98 */
#include "ps2types.h"

/*
 * func_0011AB98 (__sseek)
 * File stream seek helper.
 * Calls func_00118878 with stream offset/descriptor fields.
 * On error (-1), clears flag 0x1000 in stream->flags (offset 0xc).
 * On success, records new offset at stream->offset (offset 0x50) and sets flag 0x1000.
 */

struct FileStream {
    u8 pad0[0xc];
    u16 flags;      /* 0x0c */
    s16 fd;         /* 0x0e */
    u8 pad1[0x3e];
    s32 offset;     /* 0x50 */
    s32 cookie;     /* 0x54 */
};

extern s32 _lseek_r(s32 cookie, s16 fd, s32 offset, s32 whence);

s32 __sseek(struct FileStream *fp, s32 offset, s32 whence) {
    s32 res;
    u16 flags;

    res = _lseek_r(fp->cookie, fp->fd, offset, whence);
    flags = fp->flags;
    if (res == -1) {
        flags &= ~0x1000;
    } else {
        fp->offset = res;
        flags |= 0x1000;
    }
    fp->flags = flags;
    return res;
}
