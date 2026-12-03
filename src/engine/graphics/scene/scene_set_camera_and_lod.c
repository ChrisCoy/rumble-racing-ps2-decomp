/* @orig func_0016B790 0x0016B790 */
#include "ps2types.h"
#include "engine/graphics/scene.h"

extern SceneMgr *g_scene_mgr;
extern u32 D_001F4B1C;
extern f32 D_001F08CC;

/*
 * Binds `cam` to the current SceneView and computes dynamic LOD thresholds
 * (lod_dist0 = 1x, lod_dist1 = 2x, lod_dist2 = 4x, inv_lod_scale = 1/x)
 * scaled down under high frame load (D_001F4B1C / D_001F08CC).
 */
void scene_set_camera_and_lod(u32 cam)
{
    SceneView *view = g_scene_mgr->current_view;
    *(u32 *)view = cam;

    u32 *cam_ptr = *(u32 **)view;
    f32 fov_metric = *(f32 *)((u8 *)cam_ptr + 0x468);
    f32 scale = 0.015f * fov_metric; /* 0x3c75c28f = 0.015f */

    f32 load_factor;
    u32 counter = D_001F4B1C;
    if (counter < 0x4c) {
        load_factor = 1.0f;
    } else {
        u32 diff;
        if (counter >= 0x65) {
            counter = 0x64;
        }
        diff = counter - 0x4b;
        load_factor = 1.0f - ((f32)diff * 0.024f); /* 0x3cc49ba6 = 0.024f */
    }

    f32 rate = D_001F08CC;
    if (rate > 0.0f) {
        f32 clamped = rate;
        if (rate > 1.0f) {
            clamped = 1.0f;
        }
        f32 factor = 1.0f - (clamped * 0.6f); /* 0x3f19999a = 0.6f */
        if (factor < load_factor) {
            load_factor = factor;
        }
    }

    scale = scale * load_factor;

    view->lod_dist0 = scale;
    view->inv_lod_scale = 1.0f / scale;

    for (s32 i = 1; i < 3; i++) {
        f32 prev = *(f32 *)((u8 *)view + 0x1180 + i * 4);
        *(f32 *)((u8 *)view + 0x1184 + i * 4) = prev * 2.0f;
    }
}
