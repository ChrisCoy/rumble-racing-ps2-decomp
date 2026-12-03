/* @orig func_00103C48 0x00103C48 */
#include "ps2types.h"
#include "sdk/libmpeg_mmi.h"

/*
 * _copyRefImage - clamp a 24x16 s16 macroblock buffer to [0, 255] and pack to u8.
 * Uses R5900 128-bit MMI SIMD (include/sdk/libmpeg_mmi.h) to match native retail speed.
 */
void _copyRefImage(u8 *dst, const s16 *src)
{
    libmpeg_mmi_copy_ref_image(dst, src);
}
