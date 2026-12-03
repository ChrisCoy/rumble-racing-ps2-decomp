/* @orig func_001075C8 0x001075C8 */
#include "ps2types.h"
/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")


/*
 * Callee declarations:
 * 0x00107E10: called via jal
 * 0x00107D28: tail called via j
 */
extern void _clearEach(void);
extern void mpeg_ipu_reset_mpeg1(void);

/*
 * Global variable at 0x001DB704 (lui 0x1e, sw $zero, -0x48fc($v0))
 * 0x001E0000 - 0x48FC = 0x001DB704
 */
extern s32 D_001DB704;

struct MpegSubContext {
    s32 field_0;
    s32 field_4;
    s32 field_8;
    u8 pad_0c[0x80 - 0x0c];
    s32 field_80;
    u8 pad_84[0xac - 0x84];
    s32 field_ac;
};

struct MpegContext {
    u8 pad_00[0x08];
    s32 field_8;
    u8 pad_0c[0x40 - 0x0c];
    struct MpegSubContext *subCtx;
};

/*
 * func_001075C8 (sceMpegReset)
 *
 * Resets MPEG decoding state: clears fields in the sub-context and main context,
 * calls func_00107E10, clears global D_001DB704, and tail-calls func_00107D28.
 */
void sceMpegReset(struct MpegContext *ctx)
{
    struct MpegSubContext *sub = ctx->subCtx;

    sub->field_0 = 0;
    sub->field_4 = 0;
    sub->field_8 = 0;
    ctx->field_8 = 0;
    sub->field_80 = -1;
    sub->field_ac = 0;

    _clearEach();

    D_001DB704 = 0;

    mpeg_ipu_reset_mpeg1();
}
