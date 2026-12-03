/* @orig func_0011B398 0x0011B398 */
#include "ps2types.h"

/* Forward declarations */
extern s32 vfprintf(void *file, const char *fmt, void *ap);
extern s32 fflush(void *file);

/*
 * Structure matching Metrowerks/MSL standard FILE (__file_rec / FILE)
 * used for buffered stream I/O formatting (__sbprintf).
 */
struct StdFile {
    u8 *buffer;         /* 0x00 */
    u32 pad04;          /* 0x04 */
    u32 buffer_size;    /* 0x08 */
    u16 flags;          /* 0x0C */
    u16 state;          /* 0x0E */
    u8 *buf_ptr;        /* 0x10 */
    u32 bytes_left;     /* 0x14 */
    u32 pad18;          /* 0x18 */
    u32 unk1C;          /* 0x1C */
    u32 pad20;          /* 0x20 */
    u32 unk24;          /* 0x24 */
    u8  pad28[0x54 - 0x28]; /* 0x28 */
    u32 unk54;          /* 0x54 */
};

/*
 * func_0011B398 (__sbprintf)
 * Sets up a temporary 1024-byte stack buffer for stream printing, calls
 * the print formatter (func_0011B450), flushes the buffer (func_00117AC8),
 * and propagates any error flags back to the source FILE stream.
 */
s32 __sbprintf(struct StdFile *fp, const char *fmt, void *ap) {
    u8 stack_buf[0x400];
    struct StdFile temp_file;
    s32 ret;

    temp_file.unk54 = fp->unk54;
    temp_file.flags = fp->flags & (u16)~0x0002;
    temp_file.state = fp->state;
    temp_file.unk1C = fp->unk1C;
    temp_file.unk24 = fp->unk24;
    temp_file.buf_ptr = stack_buf;
    temp_file.bytes_left = sizeof(stack_buf);
    temp_file.buffer = stack_buf;
    temp_file.buffer_size = sizeof(stack_buf);
    temp_file.pad18 = 0;

    ret = vfprintf(&temp_file, fmt, ap);
    if (ret >= 0) {
        if (fflush(&temp_file) != 0) {
            ret = -1;
        }
    }

    if (temp_file.flags & 0x0040) {
        fp->flags |= 0x0040;
    }

    return ret;
}
