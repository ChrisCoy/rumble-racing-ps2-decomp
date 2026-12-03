/* @orig func_00107520 0x00107520 */
#include "ps2types.h"

extern void _getpic(void *mpeg);

/*
 * func_00107520 (sceMpegGetPictureRAW8xy)
 * Configures RAW8 picture decoding parameters with x/y macroblock dimensions
 * and clears the status field before calling func_00107870.
 */
void sceMpegGetPictureRAW8xy(void *mpeg, u32 image_buf, s32 mb_width, s32 mb_height) {
    u8 *work = *(u8 **)((u8 *)mpeg + 0x40);

    *(s32 *)(work + 0xe0) = mb_height << 4;
    *(u32 *)(work + 0xd8) = (image_buf & 0x0fffffff) | 0x20000000;
    *(s32 *)(work + 0xe4) = mb_width * mb_height;
    *(s32 *)(work + 0xdc) = mb_width << 4;
    *(s32 *)(work + 0xb0) = 0;

    _getpic(mpeg);
}
