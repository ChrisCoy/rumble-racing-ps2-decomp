#include "ps2types.h"

extern void gfx_plate_render_text(s32 car_slot, void *plate_str); /* func_001CC180 */
extern u8 D_00228704[];

/*
 * gfx_plate_build_all (@orig func_001CC2E0)
 *
 * Iterates over active race cars (count at gp+0xAE0, pointers at gp+0xBB0),
 * looks up each car's 11-byte license-plate string in D_00228704, and renders
 * its dynamic plate texture.
 */
void gfx_plate_build_all(void)
{
    s32 i;
    for (i = 0; i < (s32)GP32(0xAE0); i++) {
        u8 *car = (u8 *)((u32 *)&GP32(0xBB0))[i];
        u8 car_id = car[0x137];
        s8 plate_idx = (s8)(&GP8(0xA80))[car_id * 8 + 1];
        s32 offset = plate_idx * 11;
        gfx_plate_render_text(i, &D_00228704[offset]);
    }
}
