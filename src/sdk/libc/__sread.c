/* @orig func_0011AAB0 0x0011AAB0 */
#include "ps2types.h"

/*
 * Original name: __sread
 * Read handler for standard I/O FILE structure (BSD/Metrowerks libc).
 * Calls the low-level read function (func_0011A918), updates file offset on
 * success, or clears the flag (0x1000) on error.
 */

struct FILE_sub {
    u8 pad0[0xc];
    u16 flags;      /* 0x0c */
    s16 file;       /* 0x0e (file descriptor / cookie) */
    u8 pad1[0x3e];
    s32 offset;     /* 0x50 */
    s32 cookie;     /* 0x54 / device context pointer */
};

extern s32 _read_r(s32 cookie, s16 fd, void *buf, s32 nbytes);

s32 __sread(struct FILE_sub *fp, void *buf, s32 nbytes) {
    s32 ret;

    ret = _read_r(fp->cookie, fp->file, buf, nbytes);
    if (ret < 0) {
        fp->flags &= ~0x1000;
    } else {
        fp->offset += ret;
    }

    return ret;
}
