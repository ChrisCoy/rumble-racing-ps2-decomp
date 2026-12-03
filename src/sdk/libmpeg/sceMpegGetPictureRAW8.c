/* @orig func_001074D8 0x001074D8 */
#include "ps2types.h"

extern s32 _getpic(void *arg0); /* func_00107870 */

/*
 * sceMpegGetPictureRAW8
 * Configures picture extraction parameters in the MPEG context struct
 * and invokes func_00107870.
 */
void sceMpegGetPictureRAW8(u32 *param_1, u32 param_2, u32 param_3)
{
    u8 *ctx = (u8 *)*(u32 *)((u8 *)param_1 + 0x40);

    *(u32 *)(ctx + 0xe4) = param_3;
    *(u32 *)(ctx + 0xd8) = (param_2 & 0x0fffffff) | 0x20000000;
    *(u32 *)(ctx + 0xdc) = 0;
    *(u32 *)(ctx + 0xb0) = 0;
    *(u32 *)(ctx + 0xe0) = 0;

    _getpic(param_1);
}
