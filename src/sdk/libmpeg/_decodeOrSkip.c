/* @orig func_00107B08 0x00107B08 */
#include "ps2types.h"

extern s32 D_001DB7AC;
extern s32 _decodeOrSkipFrame(void *ctx, s32 currentFrame, s32 targetFrame);
extern s32 _decodeOrSkipField(void *ctx, s32 currentFrame, s32 targetFrame);

/* _decodeOrSkip: when the decoder mode (D_001DB7AC) is 3 decode via func_001079E0, otherwise skip via func_00107B48. */
s32 _decodeOrSkip(void *ctx, s32 currentFrame, s32 targetFrame) {
    if (D_001DB7AC != 3) {
        return _decodeOrSkipField(ctx, currentFrame, targetFrame);
    } else {
        return _decodeOrSkipFrame(ctx, currentFrame, targetFrame);
    }
}
