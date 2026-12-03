/* @orig func_00106588 0x00106588 */
#include "ps2types.h"

/* Forward declarations */
extern void *D_001DB5E4;
extern void sprintf(void *dst, const char *fmt, ...);
extern void _Error(void *msg);

struct OutSizeContext {
    u8 pad0[0x40];
    struct OutSizeTarget {
        u8 pad0[0xdc];
        s32 max_w;      /* 0xdc */
        s32 max_h;      /* 0xe0 */
        s32 max_area;   /* 0xe4 */
    } *target;          /* 0x40 */
};

struct OutSizeInfo {
    s32 pad0;
    s32 width;          /* 0x04 */
    s32 height;         /* 0x08 */
    s32 elem_width;     /* 0x0c */
    s32 elem_height;    /* 0x10 */
};

/*
 * Checks whether the output dimensions or area defined in info fit within
 * the limits specified by the global context. If out of bounds, formats and
 * logs an error message.
 */
s32 _isOutSizeOK(struct OutSizeInfo *info) {
    char msgBuffer[256];
    struct OutSizeContext *ctx;
    struct OutSizeTarget *target;
    s32 ok;

    ctx = (struct OutSizeContext *)D_001DB5E4;
    target = ctx->target;

    if (target->max_h == 0) {
        ok = (target->max_area >= (info->elem_width * info->elem_height));
    } else {
        ok = 0;
        if (target->max_w >= info->width) {
            ok = (target->max_h >= info->height);
        }
    }

    if (!ok) {
        sprintf(msgBuffer, (const char *)0x001E6118, info->width, info->height);
        _Error(msgBuffer);
    }

    return ok;
}
