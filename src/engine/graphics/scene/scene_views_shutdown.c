#include "ps2types.h"
#include "engine/graphics/scene.h"

extern void scene_vis_shutdown(void *vis_list); /* func_0016F190 */
extern u8 g_scene_mgr[]; /* $gp-0x6648 */

/* Releases the sector visibility table for every active SceneView. */
void scene_views_shutdown(void)
{
    s32 i;
    u32 offset = 0;

    for (i = 0; ; i++) {
        SceneMgr *mgr = *(SceneMgr **)g_scene_mgr;
        if (i >= mgr->view_count) {
            break;
        }
        scene_vis_shutdown((u8 *)mgr + offset + __builtin_offsetof(SceneMgr, views) +
                      __builtin_offsetof(SceneView, vis_list));
        offset += SCENE_VIEW_SIZE;
    }
}
