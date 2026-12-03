#include "ps2types.h"
#include "engine/graphics/scene.h"

/*
 * Binds the active world/track struct to g_scene_mgr->world and copies its
 * sector count into every active SceneView.
 */
void scene_set_world(s32 world)
{
    extern s32 *g_scene_mgr_gp;
    s32 *mgr = g_scene_mgr_gp;
    s32 count;
    s32 offset = 0;
    s32 i;

    *mgr = world;
    count = mgr[__builtin_offsetof(SceneMgr, view_count) / 4];

    for (i = 0; i < count; i++) {
        s32 tmp = *(s32 *)(world + 0xC);
        tmp = *(s32 *)(tmp + 0x10);
        *(s32 *)((s32)mgr + offset + __builtin_offsetof(SceneMgr, views) +
                 __builtin_offsetof(SceneView, sector_count)) = *(s16 *)tmp;
        offset += SCENE_VIEW_SIZE;
    }
}
