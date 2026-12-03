/* @orig func_0011AB18 0x0011AB18 */
#include "ps2types.h"

/*
 * Structure representing the FILE / stream object in Metrowerks MSL C library.
 * Offsets:
 *   0x0C: u16 flags (__mode / __state)
 *   0x0E: s16 file_descriptor
 *   0x54: u32 buffer / handle / context pointer
 */
struct __FILE {
    u8 pad00[0x0C];
    u16 flags;
    s16 fd;
    u8 pad10[0x44];
    u32 handle;
};

extern s32 _lseek_r(u32 handle, s16 fd, s32 offset, s32 whence);
extern s32 _write_r(u32 handle, s16 fd, const void *buf, s32 count);

/*
 * func_0011AB18 (__swrite)
 *
 * Flushes or seeks if appending (flag 0x100), clears flag 0x1000,
 * and calls the underlying write function func_0011CC70.
 */
s32 __swrite(struct __FILE *fp, const void *buf, s32 count) {
    if (fp->flags & 0x0100) {
        _lseek_r(fp->handle, fp->fd, 0, 2);
    }

    fp->flags &= ~0x1000;

    return _write_r(fp->handle, fp->fd, buf, count);
}
