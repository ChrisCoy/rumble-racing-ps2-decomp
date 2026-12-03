#include "ps2types.h"
#include "engine/graphics/scene.h"

extern SceneMgr *g_scene_mgr;

/* Sets the number of active viewports (1 for single-player, 2 for split-screen). */
void scene_set_view_count(u32 count)
{
    g_scene_mgr->view_count = (s32)count;
}
