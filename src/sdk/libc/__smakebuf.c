/* @orig func_001188D8 0x001188D8 */
#include "ps2types.h"

/*
 * __smakebuf: Allocates or sets up a standard I/O buffer for a FILE stream.
 */

struct FILE_stream {
    u8 *ptr;          /* 0x00: _p */
    s32 r;            /* 0x04: _r */
    s32 w;            /* 0x08: _w */
    u16 flags;        /* 0x0C: _flags */
    s16 file;         /* 0x0E: _file */
    u8 *base;         /* 0x10: _bf._base */
    s32 size;         /* 0x14: _bf._size */
    s32 lbfsize;      /* 0x18: _lbfsize */
    u8 *cookie;       /* 0x1C: _cookie */
    void *close_fn;   /* 0x20: _close */
    void *read_fn;    /* 0x24: _read */
    void *seek_fn;    /* 0x28: _seek */
    void *write_fn;   /* 0x2C: _write */
    u8 pad[0x14];     /* 0x30 */
    u8 nb_buf;        /* 0x44: nb_buf (offset 0x43 is unbuffered 1-byte buf) */
    u8 pad2[0x7];     /* 0x45 */
    s32 blksize;      /* 0x4C: _blksize */
    u8 pad3[0x4];     /* 0x50 */
    struct FILE_ext *ext; /* 0x54: extension / context */
};

struct FILE_ext {
    u8 pad[0x3C];
    void *cleanup_fn; /* 0x3C */
};

struct stat_buf {
    u32 dummy;
    u32 st_mode;      /* 0x04: st_mode */
    u8 pad[0xA8];
};

extern s32 libc_isatty_stub(s16 fd);
extern s32 _fstat_r(struct FILE_ext *ext, s16 fd, struct stat_buf *sb);
extern void *_malloc_r(struct FILE_ext *ext, s32 size);
extern void __sseek(void);
extern void func_00117D78(void);

void __smakebuf(struct FILE_stream *fp) {
    struct stat_buf sb;
    s32 could_be_tty;
    u8 *buf;
    s32 size;

    if (fp->flags & 2) {
        fp->size = 1;
        fp->base = (u8 *)fp + 0x43;
        fp->ptr = (u8 *)fp + 0x43;
        return;
    }

    if (fp->file >= 0 && _fstat_r(fp->ext, fp->file, &sb) >= 0) {
        could_be_tty = ((sb.st_mode & 0xF000) == 0x2000);
        if ((sb.st_mode & 0xF000) == 0x8000) {
            if (fp->seek_fn == (void *)__sseek) {
                fp->blksize = 0x400;
                fp->flags |= 0x400;
                goto alloc;
            }
        }
        fp->flags |= 0x800;
    } else {
        could_be_tty = 0;
        fp->flags |= 0x800;
    }

alloc:
    size = 0x400;
    buf = (u8 *)_malloc_r(fp->ext, size);
    if (buf == NULL) {
        fp->base = (u8 *)fp + 0x43;
        fp->flags |= 2;
        fp->size = 1;
        fp->ptr = (u8 *)fp + 0x43;
    } else {
        fp->base = buf;
        fp->ext->cleanup_fn = (void *)func_00117D78;
        fp->flags |= 0x80;
        fp->size = size;
        fp->ptr = buf;
        if (could_be_tty && libc_isatty_stub(fp->file) != 0) {
            fp->flags |= 1;
        }
    }
}
