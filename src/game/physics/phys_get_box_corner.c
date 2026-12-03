/* @orig func_001532A0 0x001532A0 */
#include "ps2types.h"

/* Copies the 16-byte corner vector at index from the collider's geometry table (*(obj+0x70) + 0x70). */
void phys_get_box_corner(u8 *collider, s32 index, u32 *out_vec)
{
    const u32 *src = (const u32 *)(*(u8 **)(collider + 0x70) + (index << 4) + 0x70);
    out_vec[0] = src[0];
    out_vec[1] = src[1];
    out_vec[2] = src[2];
    out_vec[3] = src[3];
}
