/* @orig func_00107670 0x00107670 */
#include "ps2types.h"

struct SceMpegCallback {
    u32 func;
    u32 data;
};

struct SceMpegInternal {
    u8 pad[0x0c];
    struct SceMpegCallback callbacks[1];
};

struct SceMpeg {
    u8 pad[0x40];
    struct SceMpegInternal *internal;
};

/* Registers a callback and userdata for the given type, returning the previous callback. */
u32 sceMpegAddCallback(struct SceMpeg *mpeg, s32 type, u32 callback, u32 data) {
    struct SceMpegCallback *entry = &mpeg->internal->callbacks[type];
    u32 prev;

    entry->data = data;
    prev = entry->func;
    entry->func = callback;
    return prev;
}
