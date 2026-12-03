/* @orig func_001030A0 0x001030A0 */
#include "ps2types.h"
#include "sdk/libmpeg_mmi.h"

/*
 * _ri0_001 - PS2 libmpeg chroma motion compensation (avg=0, horiz=0, vert=1).
 * Uses R5900 128-bit MMI SIMD (include/sdk/libmpeg_mmi.h) to match native retail speed.
 */
void _ri0_001(LibmpegMcCtx *ctx)
{
    libmpeg_mc_chroma(ctx, 0, 1, 0);
}
