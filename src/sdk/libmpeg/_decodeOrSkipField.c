/* @orig func_00107B48 0x00107B48 */
#include "ps2types.h"

/* Forward declarations of external functions */
extern s32 _nextHeader(void); /* func_001056E8 */
extern s32 _decPicture(void *param_1); /* func_00106010 */
extern void _outputFrame(s32 a0, s32 a1); /* func_001060F0 */
extern s32 _updateRefImage(s32 a0); /* func_001061A8 */
extern void _dispatchMpegCbNodata(void *a0); /* func_001076E8 */
extern void _sceMpegFlush(void *a0); /* func_00107CB8 */

/* External globals */
/* lui 0x1e:
 * 0x001e0000 - 0x48e4 = 0x001db71c
 * 0x001e0000 - 0x48fc = 0x001db704
 * 0x001e0000 - 0x4854 = 0x001db7ac
 */
extern s32 D_001DB704;
extern s32 D_001DB71C;
extern s32 D_001DB7AC;

struct SubContext {
    s32 state;          /* 0x00 */
    s32 fieldIndex;     /* 0x04 */
    s32 initialized;    /* 0x08 */
    u8  pad0C[0xA0];    /* 0x0c .. 0xab */
    s32 baseIndex;      /* 0xAC */
    u8  padB0[0x24];    /* 0xb0 .. 0xd3 */
    s32 modeFlag;       /* 0xD4 */
};

struct Context {
    u8  pad00[0x08];    /* 0x00 .. 0x07 */
    s32 offset;         /* 0x08 */
    u8  pad0C[0x34];    /* 0x0c .. 0x3f */
    struct SubContext *sub; /* 0x40 */
};

/*
 * func_00107B48 (original name: _decodeOrSkipField)
 *
 * Decodes or skips a field within a stream/record context.
 * Returns status code / decode result (0, 1, or -1).
 */
s32 _decodeOrSkipField(struct Context *ctx, s32 currentField, s32 maxFields) {
    struct SubContext *sub = ctx->sub;
    s32 shouldDecode = 0;
    s32 result = 0;
    s32 expectedMode;

    D_001DB71C = 0;

    if (maxFields == -1 || currentField < maxFields) {
        shouldDecode = 1;
    }

    if (sub->initialized == 0) {
        ctx->offset = 0;
        sub->initialized = 1;
    }

    if (_updateRefImage(0) != 0 && shouldDecode != 0) {
        _decPicture((void *)D_001DB704);
    }

    D_001DB71C = 1;

    if (_nextHeader() == 0) {
        _sceMpegFlush(ctx);
        sub->state = 1;
        return 0;
    }

    expectedMode = (sub->modeFlag == 1) ? 2 : 1;
    if (D_001DB7AC != expectedMode) {
        return -1;
    }

    if (_updateRefImage(1) != 0) {
        if (shouldDecode != 0) {
            if (_decPicture((void *)D_001DB704) != 0) {
                result = 1;
            }
        }
    }

    _outputFrame(D_001DB704, sub->fieldIndex);
    D_001DB71C = 0;
    ctx->offset = D_001DB704 - sub->baseIndex;
    D_001DB704++;
    sub->fieldIndex++;

    if (shouldDecode == 0) {
        _dispatchMpegCbNodata(ctx);
    }

    return result;
}
