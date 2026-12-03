#include "ps2types.h"
#include "engine/graphics/scene.h"

extern void scene_set_view_count(u32 count); /* func_0016B110 */
extern void scene_views_init(void);          /* func_0016AF10 */
extern void scene_select_view(s32 index);    /* func_0016B0F0 */

extern SceneMgr *g_scene_mgr; /* $gp-0x6648 */

/*
 * Initializes the scene manager for `view_count` viewports (1 or 2),
 * assigning each view's draw_buf_base from `buf_base` in `buf_stride` steps,
 * initializing all views, and selecting view 0.
 */
void scene_init(u32 view_count, s32 buf_stride, s32 buf_base)
{
    s32 i;
    u8 *base;

    scene_set_view_count(view_count);

    g_scene_mgr->view_buf_stride = buf_stride;
    g_scene_mgr->view_buf_base = buf_base;

    i = 0;
    base = (u8 *)g_scene_mgr;
    while (i < g_scene_mgr->view_count) {
        SceneView *view = (SceneView *)(base + __builtin_offsetof(SceneMgr, views));
        view->draw_buf_base = buf_base;
        buf_base += buf_stride;
        base += SCENE_VIEW_SIZE;
        i++;
    }

    scene_views_init();
    scene_select_view(0);
}
