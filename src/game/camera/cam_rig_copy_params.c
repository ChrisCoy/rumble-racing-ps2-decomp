/* @orig func_00156F50 0x00156F50 */
#include "ps2types.h"

/* Copies camera rig configuration parameters from src into dst and zeroes scratch/velocity state. */
void cam_rig_copy_params(u8 *dst, const u8 *src)
{
    *(f32 *)(dst + 0x0c) = *(const f32 *)(src + 0x00);
    *(f32 *)(dst + 0x10) = *(const f32 *)(src + 0x04);
    *(f32 *)(dst + 0x18) = *(const f32 *)(src + 0x0c);
    *(u32 *)(dst + 0x00) = 0;
    *(u32 *)(dst + 0x40) = *(const u32 *)(src + 0x14);
    *(u32 *)(dst + 0x44) = *(const u32 *)(src + 0x18);
    *(u32 *)(dst + 0x48) = 0;
    *(u32 *)(dst + 0x30) = 0;
    *(u32 *)(dst + 0x34) = 0;
    *(u32 *)(dst + 0x38) = 0;
    *(u32 *)(dst + 0x3c) = 0;
}
