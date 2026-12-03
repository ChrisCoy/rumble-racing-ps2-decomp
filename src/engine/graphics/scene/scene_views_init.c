#include "ps2types.h"
#include "engine/graphics/scene.h"

extern void scene_vis_init(void *vis_list); /* func_0016F010 */
extern SceneMgr *g_scene_mgr;

/*
 * Initializes every active SceneView: assigns view_index, clears cam and
 * cull_param, and resets its sector visibility table via func_0016F010.
 */
void scene_views_init(void)
{
    s32 i;
    SceneMgr *mgr = g_scene_mgr;
    s32 count = mgr->view_count;
    u8 *entry = (u8 *)mgr;

    for (i = 0; i < count; i++) {
        SceneView *view = (SceneView *)(entry + __builtin_offsetof(SceneMgr, views));
        view->view_index = i;
        view->cam = NULL;
        *(s32 *)&view->cull_param = 0;
        scene_vis_init(view->vis_list);
        entry += SCENE_VIEW_SIZE;
    }
}
