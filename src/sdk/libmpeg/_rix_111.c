/* @orig func_001039A8 0x001039A8 */
#include "ps2types.h"
#include "sdk/libmpeg_mmi.h"

/*
 * _rix_111 - PS2 libmpeg luma motion compensation (avg=1, horiz=1, vert=1).
 * Uses R5900 128-bit MMI SIMD (include/sdk/libmpeg_mmi.h) to match native retail speed.
 */
void _rix_111(LibmpegMcCtx *ctx)
{
    libmpeg_mc_luma(ctx, 1, 1, 1);
}
