/* @orig func_001079E0 0x001079E0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 _decPicture(s32 a0); /* func_00106010 */
extern void _outputFrame(s32 a0, s32 a1); /* func_001060F0 */
extern s32 _updateRefImage(s32 a0); /* func_001061A8 */
extern void _dispatchMpegCbNodata(void *a0); /* func_001076E8 */

/*
 * Global variables at 0x001DB704, 0x001DB71C, 0x001DB7AC
 * (lui 0x1e with negative offsets: 0x1e0000 - 0x48fc = 0x1db704,
 *  0x1e0000 - 0x48e4 = 0x1db71c, 0x1e0000 - 0x4854 = 0x1db7ac)
 */
extern s32 D_001DB704;
extern s32 D_001DB71C;
extern s32 D_001DB7AC;

struct ContextSub {
    u8 pad0[4];
    s32 field_4;
    s32 field_8;
    u8 padC[0xA0];
    s32 field_AC;
};

struct Context {
    u8 pad0[8];
    s32 field_8;
    u8 padC[0x34];
    struct ContextSub *sub;
};

/*
 * func_001079E0 (_decodeOrSkipFrame)
 * Decodes or skips the current video frame depending on frame timing/indices.
 */
s32 _decodeOrSkipFrame(struct Context *ctx, s32 currentFrame, s32 targetFrame) {
    s32 skipped = 0;
    struct ContextSub *sub = ctx->sub;
    s32 result;

    if (targetFrame == -1 || currentFrame < targetFrame) {
        if (sub->field_8 == 0) {
            ctx->field_8 = 0;
            sub->field_8 = 1;
        }
        if (_updateRefImage(0) != 0) {
            result = _decPicture(D_001DB704) > 0;
        } else {
            result = 0;
        }
    } else {
        skipped = 1;
        result = _updateRefImage(0);
        _dispatchMpegCbNodata(ctx);
    }

    _outputFrame(D_001DB704, sub->field_4);

    if (D_001DB7AC != 3 && !skipped) {
        D_001DB71C = (D_001DB71C < 1);
    }

    ctx->field_8 = D_001DB704 - sub->field_AC;

    if (D_001DB71C == 0) {
        D_001DB704++;
        sub->field_4++;
    }

    return result;
}
