#include "ps2types.h"
#include "game/actor.h"

typedef struct PhysWorldMgr {
    u8   pad_00[0x08];
    void (*on_step)(f32 dt); /* +0x08 */
    u8   pad_0C[0x6C - 0x0C];
    void *collision_world;   /* +0x6C */
} PhysWorldMgr;

/* Original passes arg0 (still in $f12) plus $a0,$a1. NOTE: callee is a naked stub declared
 * (void); its definition needs (f32, void *, void *) so C callers pass the right registers. */
extern void fx_emit_collision_sparks(f32 dt, void *arg0, void *phys_obj); /* func_00135E90 */
extern void phys_broadphase_check_body(void *collision_world, void *phys_obj); /* func_0014AE90 */

extern void *D_001F0FFC;
extern PhysWorldMgr *D_001F0FF8;
extern Actor *D_001F22A0;
extern s32 D_001F2270;
extern Actor *D_001F2280[];

/*
 * Advances the active physics world by `dt`: updates D_001F0FFC against the
 * primary car's physics_obj, registers all active car physics_objs with
 * D_001F0FF8->collision_world, and invokes D_001F0FF8->on_step(dt).
 */
void phys_world_step(f32 dt)
{
    s32 i;

    if (D_001F0FFC != NULL) {
        fx_emit_collision_sparks(dt, D_001F0FFC, D_001F22A0->physics_obj);
    }

    if (D_001F0FF8 != NULL) {
        for (i = 0; i < D_001F2270; i++) {
            phys_broadphase_check_body(D_001F0FF8->collision_world, D_001F2280[i]->physics_obj);
        }

        if (D_001F0FF8->on_step != NULL) {
            D_001F0FF8->on_step(dt);
        }
    }
}
