/* @orig func_00156AB0 0x00156AB0 */
#include "ps2types.h"

extern void phys_body_destroy(u32 rig_data);

typedef struct CamTargetRigSlot {
    u32 target_actor;
    u32 rig_data;
    u32 prev_target;
    u32 init_timer;
    u32 timer;
} CamTargetRigSlot;

extern CamTargetRigSlot D_000004B0[]; /* 2 per-player camera target rig slots ($gp+0x4B0) */

/* Releases both per-player camera target-lock physics rigs. */
void cam_target_rig_shutdown(void) {
    s32 i;
    for (i = 0; i < 2; i++) {
        phys_body_destroy(D_000004B0[i].rig_data);
    }
}
