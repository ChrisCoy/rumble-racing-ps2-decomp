#include "ps2types.h"
#include "game/actor.h"
#include "engine/graphics/scene.h"

extern void prop_queue_sector(s32 sector_index); /* func_001AEB40 */
extern void prop_queue_bounds(s32 eye_pos_addr); /* func_001AEB90 */
extern SceneMgr *g_scene_mgr;

/*
 * Renders the current viewport's visible actors (callback op 3), triggers
 * per-sector hooks (func_001AEB40) for every visible sector, and finalizes
 * with func_001AEB90(&cam->eye_pos).
 */
void scene_render_vis_actors(void)
{
    SceneView *view;
    s32 count1;
    s32 count2;
    s32 i;

    view = g_scene_mgr->current_view;
    count1 = view->vis_actor_count;

    for (i = 0; i < count1; i++) {
        Actor *actor = (Actor *)view->vis_actors[i];
        void (*cb)(s32, void *, s32, s32) = (void (*)(s32, void *, s32, s32))actor->class_fn;
        cb(3, actor, 0, 0);
    }

    count2 = view->sector_count;
    if (count2 > 0) {
        u8 *entry = view->vis_list;
        for (i = 0; i < count2; i++) {
            if (entry[4] & 1) {
                prop_queue_sector(i);
            }
            entry += 8;
        }
    }

    prop_queue_bounds(*(s32 *)view + 0x2F0);
}
