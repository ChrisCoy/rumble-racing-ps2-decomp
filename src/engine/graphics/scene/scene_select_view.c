#include "ps2types.h"
#include "engine/graphics/scene.h"

extern SceneMgr *g_scene_mgr;

/* Selects viewport `index` (0 or 1) as the active SceneView. */
void scene_select_view(s32 index)
{
    SceneMgr *mgr = g_scene_mgr;
    mgr->current_view = (SceneView *)((u8 *)mgr + index * SCENE_VIEW_SIZE +
                                      __builtin_offsetof(SceneMgr, views));
}
