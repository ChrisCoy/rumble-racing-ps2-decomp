/* @orig func_001C5E30 0x001C5E30 */
#include "ps2types.h"

/*
 * func_001C5E30
 * Screen / display layout configuration and element positioning based on mode / splitscreen setup.
 */

void frontend_showroom_setup_views(f32 arg0, f32 arg1, s32 screenCount, s32 playerCount, s32 mode);
extern u32 track_get_world(void); /* func_00160170 */
extern void scene_set_world(u32); /* func_0016B900 */
extern void scene_set_view_count(u32); /* func_0016B110 */
extern void scene_select_view(s32); /* func_0016B0F0 */
extern void scene_set_camera_and_lod(u32); /* func_0016B790 */
extern void camera_set_fov(void *obj, s32 update, f32 val); /* func_00155500 */
extern void camera_set_viewport(u32, s32, f32, f32, f32, f32); /* func_001555F0 */
extern void frontend_cam_init_slot(s32); /* func_001C5160 */
extern void frontend_cam_update(s32, s32, s32); /* func_001C51F0 */
extern void text_set_scale_xy(f32, f32); /* func_0012B880 */
extern void frontend_showroom_set_slot(s32, s32); /* func_001C5BF0 */
extern void text_set_clip_from_cam(u32); /* func_0012B830 */
extern void prim_set_viewport_from_cam(u32); /* func_001703C0 */

void frontend_showroom_setup_views(f32 arg0, f32 arg1, s32 screenCount, s32 playerCount, s32 mode) {
    s32 i;
    u8 *ptr;

    if (mode == 0) {
        GP32(0xB80) = 0;
        {
            u32 val = track_get_world();
            ptr = (u8 *)GP32(0x120C);
            *(u32 *)(ptr + 0x788) = val;
        }
        ptr = (u8 *)GP32(0x120C);
        scene_set_world(*(u32 *)(ptr + 0x788));
        scene_set_view_count((u32)screenCount);

        GPF32(-0x3D38) = arg1;
        GPF32(0x34B0) = arg0;
        GP32(-0x3D3C) = playerCount;

        for (i = 0; i < screenCount; i++) {
            scene_select_view(i);
            ptr = (u8 *)GP32(0x120C);
            scene_set_camera_and_lod(*(u32 *)(ptr + 0xD8 + i * 4));
            ptr = (u8 *)GP32(0x120C);
            camera_set_fov((void *)*(u32 *)(ptr + 0xD8 + i * 4), 0, 1.0471976f);
            ptr = (u8 *)GP32(0x120C);
            camera_set_viewport(*(u32 *)(ptr + 0xD8 + i * 4), 1, 0.0f,
                          (f32)((i * 448) / screenCount), 512.0f, (f32)(448 / screenCount));
            frontend_cam_init_slot(i);
            frontend_cam_update(i, screenCount, 1);
        }

        for (i = 0; i < 16; i++) {
            ((u32 *)&GP32(0x3500))[i] = 0;
        }
        {
            f32 lut_val = *(f32 *)((u8 *)GP32(0x954) + (2048 << 2));
            GPF32(0x3500) = lut_val;
            GPF32(0x3504) = lut_val;
            GPF32(0x3508) = lut_val;
        }
        GP32(0x353C) = 0x3F800000;
        GP8(0x3590) = 1;
        GP8(0x3591) = 1;
        GP32(0x3540) = 0x3F800000;
        GP32(0x3544) = 0x3F800000;
        GP32(0x3548) = 0x3F800000;
        GP32(0x354C) = 0;
        for (i = 0; i < 8; i++) {
            ((u32 *)&GP32(0x3550))[i] = 0;
        }
        GPF32(-0x5D40) = (f32)screenCount;
        GP32(0x3570) = 0x3F800000;
        GP32(0x3574) = 0x3F800000;
        GP32(0x3578) = 0x3F800000;
        GP32(0x357C) = 0x3F800000;

        text_set_scale_xy(1.0f, GPF32(-0x5D40));
        GP8(0x34AC) = (u8)(screenCount * playerCount);

        if (screenCount == 1 && playerCount == 1) {
            ptr = (u8 *)GP32(0x120C);
            *(u32 *)(ptr + 0x784) = 0;
        }

        ptr = (u8 *)GP32(0x120C);
        if (*(s16 *)ptr == 0x708) {
            GP32(-0x7C0) = 0x3E000000;
            GP32(-0x7B8) = 0x3E200000;
            GP32(-0x7B0) = 0;
            GP32(-0x7A8) = 0;
        } else if (*(s16 *)ptr == 0x6A4) {
            if (playerCount == 2) {
                GP32(-0x7C0) = 0x3F21999A;
                GP32(-0x7B8) = 0;
                GP32(-0x7B0) = 0x3D8CCCCD;
                GP32(-0x7A8) = 0;
            } else {
                GP32(-0x7C0) = 0x3E81999A;
                GP32(-0x7B8) = 0;
                GP32(-0x7B0) = 0;
                GP32(-0x7A8) = 0;
            }
        } else {
            GP32(-0x7C0) = 0;
            GP32(-0x7B8) = 0;
            GP32(-0x7B0) = 0;
            GP32(-0x7A8) = 0;
        }
    } else if (mode == 3) {
        scene_set_view_count((u32)screenCount);

        GPF32(-0x3D38) = arg1;
        GPF32(0x34B0) = arg0;
        GP32(-0x3D3C) = playerCount;

        for (i = 0; i < screenCount; i++) {
            scene_select_view(i);
            ptr = (u8 *)GP32(0x120C);
            scene_set_camera_and_lod(*(u32 *)(ptr + 0xD8 + i * 4));
            ptr = (u8 *)GP32(0x120C);
            camera_set_fov((void *)*(u32 *)(ptr + 0xD8 + i * 4), 0, 1.0471976f);
            ptr = (u8 *)GP32(0x120C);
            camera_set_viewport(*(u32 *)(ptr + 0xD8 + i * 4), 1, 0.0f,
                          (f32)((i * 448) / screenCount), 512.0f, (f32)(448 / screenCount));
            frontend_cam_init_slot(i);
            frontend_cam_update(i, screenCount, 1);
        }

        GPF32(-0x5D40) = (f32)screenCount;
        text_set_scale_xy(1.0f, GPF32(-0x5D40));
        GP8(0x34AC) = (u8)(screenCount * playerCount);

        if (screenCount == 1 && playerCount == 1) {
            ptr = (u8 *)GP32(0x120C);
            *(u32 *)(ptr + 0x784) = 0;
        }

        if (playerCount == 2) {
            GP32(-0x7C0) = 0x3EA00000;
            GP32(-0x7B8) = 0;
            GP32(-0x7B0) = 0xBEA00000;
            GP32(-0x7A8) = 0;
        } else {
            GP32(-0x7C0) = 0;
            GP32(-0x7B8) = 0;
            GP32(-0x7B0) = 0;
            GP32(-0x7A8) = 0;
        }
    } else if (mode == 1) {
        for (i = 0; i < 2; i++) {
            ptr = (u8 *)GP32(0x120C);
            *(u32 *)(ptr + 0x780 + i * 4) = 0;
        }

        for (i = 0; i < 3; i++) {
            frontend_showroom_set_slot(i, 1);
        }

        ptr = (u8 *)GP32(0x120C);
        camera_set_fov((void *)*(u32 *)(ptr + 0xD8), 0, 1.0471976f);
        ptr = (u8 *)GP32(0x120C);
        camera_set_fov((void *)*(u32 *)(ptr + 0xDC), 0, 1.0471976f);
        ptr = (u8 *)GP32(0x120C);
        camera_set_viewport(*(u32 *)(ptr + 0xD8), 1, 0.0f, 0.0f, 512.0f, 448.0f);

        ptr = (u8 *)GP32(0x120C);
        text_set_clip_from_cam(*(u32 *)(ptr + 0xD8));
        ptr = (u8 *)GP32(0x120C);
        prim_set_viewport_from_cam(*(u32 *)(ptr + 0xD8));

        GPF32(-0x5D40) = 1.0f;
        text_set_scale_xy(1.0f, 1.0f);
    }
}
