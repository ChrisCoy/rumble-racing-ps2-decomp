/* @orig func_001B4570 0x001B4570 */
#include "ps2types.h"

/*
 * Callees and global data
 */
extern f32 camera_depth_of_point(void *camera, void *pos);
extern void dyn_shadow_set_cam_res(s32 a0, s32 a1);

struct DataHolder {
    u8 pad[0x1184];
    f32 min_val;
    f32 max_val;
};

struct GlobalContext {
    u32 unk0;
    struct DataHolder *data;
};

struct Entry {
    s32 val0;
    s32 val1;
};

extern struct GlobalContext *g_scene_mgr;
extern struct Entry D_001ED0F0[];

/*
 * Calculates an index (0 to 3) based on a sampled value from func_00155B10
 * relative to the range [half_min, max_val], then invokes func_001B44B0 with
 * the entry at that index.
 */
void dyn_shadow_select_lod(void *camera, void *pos) {
    f32 max_val = g_scene_mgr->data->max_val;
    f32 half_min = g_scene_mgr->data->min_val / 2.0f;
    f32 val = camera_depth_of_point(camera, pos);
    s32 index;

    if (val >= max_val) {
        index = 3;
    } else if (val < half_min) {
        index = 0;
    } else {
        index = (s32)(((val - half_min) / (max_val - half_min)) * 4.0f);
    }

    dyn_shadow_set_cam_res(D_001ED0F0[index].val0, D_001ED0F0[index].val1);
}
