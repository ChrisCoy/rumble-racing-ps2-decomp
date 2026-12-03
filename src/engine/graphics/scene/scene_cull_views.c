#include "ps2types.h"
#include "game/camera.h"
#include "engine/graphics/scene.h"

extern void camera_set_model_matrix(void *cam, void *mtx); /* func_00154E30 */
extern u8 *track_visi_get_row(u8 sector_id); /* func_00160D70 */
extern void scene_vis_clear(void *vis_list); /* func_0016F270 */
extern void scene_vis_cull_sectors(f32 cull_param, void *vis_list, void *cam, void *world); /* func_0016F2A0 */

#define SCENE_MGR_GP (*(SceneMgr **)(ps2_gp - 0x6648))

/*
 * Runs per-viewport visibility culling for every active SceneView:
 * resets the camera model matrix, clears vis_list (func_0016F270), seeds
 * PVS bytes from the camera's current sector (func_00160D70), and runs
 * frustum culling (func_0016F2A0).
 */
void scene_cull_views(void)
{
    SceneMgr *mgr = *(SceneMgr **)&SCENE_MGR_GP;
    s32 count = mgr->view_count;
    s32 i;
    u8 *view_ptr = (u8 *)&mgr->views[0];

    for (i = 0; i < count; i++) {
        SceneView *view = (SceneView *)view_ptr;
        Camera *cam = (Camera *)view->cam;
        u8 *vis_list = view->vis_list;
        u8 *pvs;
        s32 j;
        s32 sector_count;

        camera_set_model_matrix(cam, NULL);
        scene_vis_clear(vis_list);

        pvs = track_visi_get_row(*(u8 *)(*(u8 **)((u8 *)cam + __builtin_offsetof(Camera, sector_id)) + 0xA));

        sector_count = view->sector_count;
        for (j = 0; j < sector_count; j++) {
            vis_list[j * 8 + 4] = pvs[j];
        }

        scene_vis_cull_sectors(view->cull_param, vis_list, view->cam, mgr->world);

        view_ptr += SCENE_VIEW_SIZE;
    }
}
