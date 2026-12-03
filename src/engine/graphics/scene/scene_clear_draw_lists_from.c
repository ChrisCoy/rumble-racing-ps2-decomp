#include "ps2types.h"
#include "engine/graphics/scene.h"

extern SceneMgr *g_scene_mgr; /* $gp-0x6648 */

/*
 * Clears vis_actor_count and draw_count in each SceneView from `index`
 * (byte offset `offset`) up to view_count.
 * The loop body lives at 0x0016B12C..0x0016B13C (before the entry point).
 */
void scene_clear_draw_lists_from(s32 index, s32 offset)
{
    for (; index < g_scene_mgr->view_count; index++) {
        SceneView *view = (SceneView *)((u8 *)g_scene_mgr + offset +
                                        __builtin_offsetof(SceneMgr, views));
        view->vis_actor_count = 0;
        view->draw_count = 0;
        offset += SCENE_VIEW_SIZE;
    }
}
