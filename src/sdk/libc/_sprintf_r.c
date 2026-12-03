/* @orig func_0011A9D8 0x0011A9D8 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 vfprintf(void *f, const char *fmt, void *ap);

/*
 * func_0011A9D8 (_sprintf_r)
 *
 * Implementation of _sprintf_r (reentrant sprintf) from standard C library.
 * Prepares a FILE-like structure on the stack (setting flags, buffer pointer,
 * and maximum buffer size / count), passes variable arguments to _vfprintf_r
 * (func_0011B450), and null-terminates the destination buffer.
 */
s32 _sprintf_r(void *reent, char *str, const char *fmt, ...)
{
    struct {
        char *p;        /* 0x00 */
        s32 r;          /* 0x04 */
        s32 w;          /* 0x08 */
        s16 flags;      /* 0x0C */
        s16 file;       /* 0x0E */
        char *bf_base;  /* 0x10 */
        s32 bf_size;    /* 0x14 */
        u8 pad[0x54 - 0x18];
        void *data;     /* 0x54 */
    } f;
    __builtin_va_list ap;

    __builtin_va_start(ap, fmt);

    f.p = str;
    f.w = 0x7FFFFFFF;
    f.flags = 0x0208;   /* __SWR | __SSTR */
    f.bf_base = str;
    f.bf_size = 0x7FFFFFFF;
    f.data = reent;

    s32 ret = vfprintf(&f, fmt, ap);

    __builtin_va_end(ap);

    *f.p = '\0';
    return ret;
}
