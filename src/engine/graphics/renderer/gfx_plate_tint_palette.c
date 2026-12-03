/* @orig func_001CB860 0x001CB860 */
#include "ps2types.h"

/* Scales 16 RGBA palette entries (64 bytes) by a 4-float RGBA scale vector. */
void gfx_plate_tint_palette(const u8 *src, u8 *dst, const f32 *scale) {
    s32 i;
    for (i = 0; i < 16; i++) {
        dst[0] = (u8)(s32)((f32)src[0] * scale[0]);
        dst[1] = (u8)(s32)((f32)src[1] * scale[1]);
        dst[2] = (u8)(s32)((f32)src[2] * scale[2]);
        dst[3] = (u8)(s32)((f32)src[3] * scale[3]);
        src += 4;
        dst += 4;
    }
}
