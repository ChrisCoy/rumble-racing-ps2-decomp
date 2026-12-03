#ifndef READABLE_SCENE_H
#define READABLE_SCENE_H

#include "ps2types.h"

/*
 * Scene / viewport cull & draw-list manager (`g_scene_mgr`, D_001EB0A8, $gp-0x6648).
 *
 * Types only: headers under include/ are not alias-mapped by
 * ps2tr/names.py, so extern declarations stay in each .c file.
 */

#define SCENE_MAX_VIEWS       2
#define SCENE_MAX_DRAW_ITEMS  300
#define SCENE_VIEW_SIZE       0x119C

typedef struct SceneView {
    void *cam;                           /* +0x0000: active Camera * for this viewport */
    u8    vis_list[0x80C];               /* +0x0004: sector visibility table (8 B/entry) */
    s32   sector_count;                  /* +0x0810: number of track sectors */
    u32   unk_814;                       /* +0x0814 */
    s32   vis_actor_count;               /* +0x0818: visible actors queued for render */
    void *vis_actors[SCENE_MAX_DRAW_ITEMS]; /* +0x081C: Actor * pointers */
    s32   draw_count;                    /* +0x0CCC: renderable objects queued */
    u32   draw_buf_base;                 /* +0x0CD0: per-view scratch/packet base */
    void *draw_list[SCENE_MAX_DRAW_ITEMS];  /* +0x0CD4: renderable object pointers */
    f32   lod_dist0;                     /* +0x1184: dynamic LOD distance 0 (1x) */
    f32   lod_dist1;                     /* +0x1188: dynamic LOD distance 1 (2x) */
    f32   lod_dist2;                     /* +0x118C: dynamic LOD distance 2 (4x) */
    f32   inv_lod_scale;                 /* +0x1190: 1.0f / lod_dist0 */
    s32   view_index;                    /* +0x1194: 0 or 1 */
    f32   cull_param;                    /* +0x1198 */
} SceneView;

typedef struct SceneMgr {
    void      *world;                    /* +0x0000: active track/world struct */
    SceneView *current_view;             /* +0x0004: selected viewport (&views[i]) */
    SceneView  views[SCENE_MAX_VIEWS];   /* +0x0008: 2 x 0x119C per-viewport contexts */
    s32        view_count;               /* +0x2340: 1 (single) or 2 (split-screen) */
    u32        view_buf_stride;          /* +0x2344 */
    u32        view_buf_base;            /* +0x2348 */
} SceneMgr;

_Static_assert(sizeof(SceneView) == SCENE_VIEW_SIZE, "SceneView size");
_Static_assert(__builtin_offsetof(SceneView, vis_list) == 0x0004, "SceneView.vis_list");
_Static_assert(__builtin_offsetof(SceneView, sector_count) == 0x0810, "SceneView.sector_count");
_Static_assert(__builtin_offsetof(SceneView, vis_actor_count) == 0x0818, "SceneView.vis_actor_count");
_Static_assert(__builtin_offsetof(SceneView, vis_actors) == 0x081C, "SceneView.vis_actors");
_Static_assert(__builtin_offsetof(SceneView, draw_count) == 0x0CCC, "SceneView.draw_count");
_Static_assert(__builtin_offsetof(SceneView, draw_buf_base) == 0x0CD0, "SceneView.draw_buf_base");
_Static_assert(__builtin_offsetof(SceneView, draw_list) == 0x0CD4, "SceneView.draw_list");
_Static_assert(__builtin_offsetof(SceneView, lod_dist0) == 0x1184, "SceneView.lod_dist0");
_Static_assert(__builtin_offsetof(SceneView, view_index) == 0x1194, "SceneView.view_index");
_Static_assert(__builtin_offsetof(SceneView, cull_param) == 0x1198, "SceneView.cull_param");

_Static_assert(__builtin_offsetof(SceneMgr, current_view) == 0x0004, "SceneMgr.current_view");
_Static_assert(__builtin_offsetof(SceneMgr, views) == 0x0008, "SceneMgr.views");
_Static_assert(__builtin_offsetof(SceneMgr, view_count) == 0x2340, "SceneMgr.view_count");
_Static_assert(__builtin_offsetof(SceneMgr, view_buf_stride) == 0x2344, "SceneMgr.view_buf_stride");
_Static_assert(__builtin_offsetof(SceneMgr, view_buf_base) == 0x2348, "SceneMgr.view_buf_base");

#endif /* READABLE_SCENE_H */
