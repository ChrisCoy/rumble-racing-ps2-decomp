/* @orig func_00107490 0x00107490 */
#include "ps2types.h"

extern s32 _getpic(void *ctx);

typedef struct MpegContext {
    u8 pad_00[0x40];
    struct MpegWork *work;
} MpegContext;

typedef struct MpegWork {
    u8 pad_00[0xb0];
    u32 field_b0;
    u8 pad_b4[0x24];
    u32 uncached_picture_buf;
    u32 field_dc;
    u32 field_e0;
    u32 field_e4;
} MpegWork;

/*
 * func_00107490 (sceMpegGetPicture)
 *
 * Sets up work buffer pointers and flags to retrieve a decoded MPEG picture,
 * converting the buffer address in a1 into uncached memory space (0x20000000 | (a1 & 0x0FFFFFFF)),
 * and invokes func_00107870.
 */
s32 sceMpegGetPicture(MpegContext *ctx, u32 picture_buf, u32 param_3) {
    MpegWork *work = ctx->work;

    work->field_b0 = 1;
    work->uncached_picture_buf = (picture_buf & 0x0fffffff) | 0x20000000;
    work->field_e4 = param_3;
    work->field_dc = 0;
    work->field_e0 = 0;

    return _getpic(ctx);
}
