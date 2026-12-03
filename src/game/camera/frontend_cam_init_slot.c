#include "ps2types.h"

extern f32 track_query_ground(void *poly_out, void *pos, void *norm_out); /* func_00162670 */

extern f32 D_001F4BA0;    /* default showroom camera distance (gp+0x34b0) */
extern f32 D_001F4BD0[];  /* showroom camera orbit params (gp+0x34e0) */
extern u8 *D_001F28FC;    /* frontend state manager (gp+0x120c) */
extern u8 D_001ED9C0[];   /* showroom car origin position (-0x3d30($gp)) */

/*
 * frontend_cam_init_slot (@orig func_001C5160)
 *
 * Initializes showroom camera orbit parameters (dist, 1.5625f, 0.75f) for
 * slot `idx` and samples ground height into the slot's camera (+0x5D0).
 */
void frontend_cam_init_slot(s32 idx)
{
    f32 dist = D_001F4BA0;
    u8 *cam;

    D_001F4BD0[idx * 3 + 0] = dist;
    *(u32 *)&D_001F4BD0[idx * 3 + 1] = 0x3fc80000; /* 1.5625f */
    *(u32 *)&D_001F4BD0[idx * 3 + 2] = 0x3f400000; /* 0.75f */

    cam = *(u8 **)(D_001F28FC + idx * 4 + 0xd8);
    *(f32 *)(*(u8 **)(D_001F28FC + idx * 4 + 0xd8) + 0x5d0) =
        track_query_ground(cam + 0x5bc, D_001ED9C0, cam + 0x5c0);
}
