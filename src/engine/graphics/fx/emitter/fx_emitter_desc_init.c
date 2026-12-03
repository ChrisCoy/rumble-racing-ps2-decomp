/* @orig func_00130030 0x00130030 */
#include "ps2types.h"

/* Initializes a default 3D particle emitter descriptor with standard timing, scale, and angle parameters. */
void fx_emitter_desc_init(u8 *desc, u32 o3d_ring, u32 user_data)
{
    *(u32 *)(desc + 0x00) = 0;
    *(u32 *)(desc + 0x04) = 0;
    *(u32 *)(desc + 0x08) = 0x02400000u;
    *(u32 *)(desc + 0x0c) = 0xc8u;       /* 200 */
    *(u32 *)(desc + 0x10) = 0x3dcccccdU; /* 0.1f */
    *(u32 *)(desc + 0x14) = o3d_ring;
    *(u32 *)(desc + 0x28) = 0x3fa00000u; /* 1.25f */
    *(u32 *)(desc + 0x2c) = 0x40200000u; /* 2.5f */
    *(u32 *)(desc + 0x30) = 0x3e000000u; /* 0.125f */
    *(u32 *)(desc + 0x34) = 0x3ec00000u; /* 0.375f */
    *(u32 *)(desc + 0x38) = 0x3f490fdbu; /* pi/4 */
    *(u32 *)(desc + 0x3c) = 0x3fc90fdbu; /* pi/2 */
    *(u32 *)(desc + 0x1c) = 0;
    *(u32 *)(desc + 0x20) = 0;
    *(u32 *)(desc + 0x24) = 0;
    *(u32 *)(desc + 0x40) = 0;
    *(u32 *)(desc + 0x70) = user_data;
    *(u32 *)(desc + 0x74) = 0;
    *(u32 *)(desc + 0x78) = 0;
    *(u32 *)(desc + 0x7c) = 0;
    *(u32 *)(desc + 0x18) = 5;
    *(u32 *)(desc + 0x80) = 0;
    *(u32 *)(desc + 0x50) = 0x40480000u; /* 3.125f */
}
