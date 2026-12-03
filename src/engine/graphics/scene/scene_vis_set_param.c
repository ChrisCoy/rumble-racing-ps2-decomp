#include "ps2types.h"
#include "engine/graphics/scene.h"

extern SceneMgr *g_scene_mgr;
extern void scene_vis_set_mode(void *vis_list, u32 value); /* func_0016F260 */

/* Propagates a parameter/flag to every active viewport's sector visibility table. */
void scene_vis_set_param(u32 value)
{
    s32 i = 0;
    s32 off = 0;

    while (1) {
        SceneMgr *mgr = g_scene_mgr;
        if (i >= mgr->view_count) {
            break;
        }
        scene_vis_set_mode((u8 *)mgr + off + __builtin_offsetof(SceneMgr, views) +
                      __builtin_offsetof(SceneView, vis_list), value);
        off += SCENE_VIEW_SIZE;
        i++;
    }
}
