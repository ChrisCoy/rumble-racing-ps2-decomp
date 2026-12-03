/* @orig func_00118318 0x00118318 */
#include "ps2types.h"

/* Forward declarations of unknown callees */
extern s32 fflush(void *fp);
extern void *memchr(const void *s, s32 c, u32 n);
extern void *memmove(void *dest, const void *src, u32 n);
extern s32 __swsetup(void *fp);

/* Standard BSD stdio FILE / __siov structures */
struct __siov {
    void *iov_base;
    s32 iov_len;
};

struct __suio {
    struct __siov *uio_iov;
    s32 uio_iovcnt;
    s32 uio_resid;
};

struct __sFILE {
    u8 *_p;             /* 0x00: current position in (some) buffer */
    s32 _r;             /* 0x04: read space left */
    s32 _w;             /* 0x08: write space left */
    s16 _flags;         /* 0x0C: flags, below; this FILE is free if 0 */
    s16 _file;          /* 0x0E: fileno, if Unix descriptor, else -1 */
    u8 *_bf_base;       /* 0x10: the buffer (or &tinybuf) */
    s32 _bf_size;       /* 0x14: buffer size */
    s32 _lbfsize;       /* 0x18: 0 or -_bf_size, for inline putc */
    void *_cookie;      /* 0x1C: cookie passed to io functions */
    s32 (*_read)(void *, char *, s32);  /* 0x20 */
    s32 (*_write)(void *, const char *, s32); /* 0x24 */
    s32 (*_seek)(void *, s32, s32);    /* 0x28 */
    void *_close;       /* 0x2C */
};

/* Flags matching standard BSD / Metrowerks stdio */
#define __SLBF  0x0001      /* line buffered */
#define __SNBF  0x0002      /* unbuffered */
#define __SRD   0x0004      /* OK to read */
#define __SWR   0x0008      /* OK to write */
#define __SERR  0x0040      /* error condition */
#define __SNPT  0x0200      /* "no push back" / "buffer full optimization" */

/**
 * func_00118318 (__sfvwrite)
 *
 * Write the given vector of strings to the given FILE.
 * Low-level buffered stdio vector writer routine.
 */
s32 __sfvwrite(struct __sFILE *fp, struct __suio *uio) {
    s32 len;
    struct __siov *iov;
    const char *p;
    s32 w;
    s32 s;
    s32 nlknown;
    s32 nldist;

    if (uio->uio_resid == 0) {
        return 0;
    }

    /* Cant write if cant walk buffer, or cant write at all */
    if ((fp->_flags & __SWR) == 0 || fp->_bf_base == NULL) {
        if (__swsetup(fp) != 0) {
            return -1;
        }
    }

    iov = uio->uio_iov;
    len = 0;

    if (fp->_flags & __SNBF) {
        /* Unbuffered: write directly in chunks of 0x400 */
        do {
            while (len == 0) {
                p = (const char *)iov->iov_base;
                len = iov->iov_len;
                iov++;
            }
            w = ((u32)len < 0x401U) ? len : 0x400;
            w = fp->_write(fp->_cookie, p, w);
            if (w <= 0) {
                goto err;
            }
            p += w;
            len -= w;
            uio->uio_resid -= w;
        } while (uio->uio_resid != 0);
        return 0;
    }

    if ((fp->_flags & __SLBF) == 0) {
        /* Fully buffered */
        do {
            w = fp->_w;
            while (len == 0) {
                p = (const char *)iov->iov_base;
                len = iov->iov_len;
                iov++;
            }
            if ((fp->_flags & __SNPT) == 0) {
                if ((u8 *)fp->_bf_base < fp->_p && (u32)w < (u32)len) {
                    /* Buffer has data and input exceeds remaining space: fill buffer and flush */
                    memmove(fp->_p, p, w);
                    fp->_p += w;
                    if (fflush(fp) != 0) {
                        goto err_loaded;
                    }
                } else if ((u32)len < (u32)fp->_bf_size) {
                    /* Fits into buffer or buffer empty */
                    memmove(fp->_p, p, len);
                    fp->_w -= len;
                    fp->_p += len;
                    w = len;
                } else {
                    /* Write directly */
                    w = fp->_write(fp->_cookie, p, fp->_bf_size);
                    if (w <= 0) {
                        goto err_loaded;
                    }
                }
            } else {
                if ((u32)len < (u32)w) {
                    w = len;
                }
                memmove(fp->_p, p, w);
                fp->_w -= w;
                fp->_p += w;
                w = len;
            }
            p += w;
            len -= w;
            uio->uio_resid -= w;
        } while (uio->uio_resid != 0);
        return 0;
    }

    /* Line buffered */
    nlknown = 0;
    do {
        while (len == 0) {
            nlknown = 0;
            p = (const char *)iov->iov_base;
            len = iov->iov_len;
            iov++;
        }
        if (!nlknown) {
            void *nl = memchr(p, '\n', len);
            if (nl != NULL) {
                nldist = (s32)((u8 *)nl - ((u8 *)p - 1));
            } else {
                nldist = len + 1;
            }
            nlknown = 1;
        }
        s = ((u32)len < (u32)nldist) ? len : nldist;
        w = fp->_w + fp->_bf_size;
        if ((u8 *)fp->_bf_base < fp->_p && w < s) {
            memmove(fp->_p, p, w);
            fp->_p += w;
            if (fflush(fp) != 0) {
                goto err;
            }
            nldist -= w;
        } else if (s < fp->_bf_size) {
            memmove(fp->_p, p, s);
            fp->_w -= s;
            fp->_p += s;
            w = s;
            nldist -= w;
        } else {
            w = fp->_write(fp->_cookie, p, fp->_bf_size);
            if (w <= 0) {
                goto err;
            }
            nldist -= w;
        }
        if (nldist == 0) {
            if (fflush(fp) != 0) {
                goto err;
            }
            nlknown = 0;
        }
        p += w;
        len -= w;
        uio->uio_resid -= w;
    } while (uio->uio_resid != 0);
    return 0;

err:
    fp->_flags |= __SERR;
    return -1;

err_loaded:
    fp->_flags |= __SERR;
    return -1;
}
