/* @orig func_001032D8 0x001032D8 */
#include "ps2types.h"
#include "sdk/libmpeg_mmi.h"

/*
 * _rix_011 - PS2 libmpeg luma motion compensation (avg=0, horiz=1, vert=1).
 * Uses R5900 128-bit MMI SIMD (include/sdk/libmpeg_mmi.h) to match native retail speed.
 */
void _rix_011(LibmpegMcCtx *ctx)
{
    libmpeg_mc_luma(ctx, 0, 1, 1);
}
