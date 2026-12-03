/* @orig func_00117AC8 0x00117AC8 */
#include "ps2types.h"

// Forward declarations & typedefs
typedef struct TargetStruct TargetStruct;

typedef s32 (*WriteFunc)(void *cookie, const void *buf, s32 size);

typedef struct FileStream {
    u8 *ptr;            // 0x00: current buffer pointer
    u8 *base;           // 0x04: (unused here)
    s32 count;          // 0x08: bytes remaining / buffer count
    u16 flags;          // 0x0C: state flags
    u16 pad0E;          // 0x0E
    u8 *buffer;         // 0x10: buffer start
    s32 buffer_size;    // 0x14: buffer size
    void *cookie;       // 0x18: (unused here)
    void *write_handle; // 0x1C: cookie / dev for write_fn
    void *read_handle;  // 0x20
    WriteFunc write_fn; // 0x24: write function pointer
    u8 pad28[0x54 - 0x28];
    TargetStruct *target; // 0x54: pointer to target/device context
} FileStream;

extern TargetStruct *_impure_ptr;

extern s32 _fwalk(TargetStruct *target, s32 (*func)(FileStream *));
extern void __sinit(TargetStruct *obj);

/*
 * func_00117AC8 (fflush)
 * Flushes buffered output data for the given file stream.
 * If stream is NULL, iterates through open streams via func_001186F0.
 */
s32 fflush(FileStream *stream) {
    TargetStruct *target;

    if (stream == NULL) {
        return _fwalk(_impure_ptr, fflush);
    }

    target = stream->target;
    if (target == NULL) {
        target = _impure_ptr;
        stream->target = target;
    }

    if (*(s32 *)((u8 *)target + 0x38) == 0) {
        __sinit(target);
    }

    if (stream->flags & 0x0008) {
        u8 *buf = stream->buffer;
        if (buf != NULL) {
            s32 bytes_to_write = (s32)(stream->ptr - buf);
            stream->ptr = buf;

            if ((stream->flags & 0x0003) == 0) {
                stream->count = stream->buffer_size;
            } else {
                stream->count = 0;
            }

            while (bytes_to_write > 0) {
                s32 written = stream->write_fn(stream->write_handle, buf, bytes_to_write);
                if (written <= 0) {
                    stream->flags |= 0x0040;
                    return -1;
                }
                bytes_to_write -= written;
                buf += written;
            }
        }
    }

    return 0;
}
