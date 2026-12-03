#include "ps2types.h"

/* Sibling-call tail jump matches the original frameless j cam_target_rig_init. */
#pragma GCC optimize ("optimize-sibling-calls")

extern u32 D_001F1B84;    /* replay camera zone list head */
extern u32 D_001F1B88;    /* active camera zone list head */
extern u32 D_001F1BC8;    /* player 0 director mode flag */
extern u32 D_001F1BCC;    /* player 1 director mode flag */
extern s32 D_001F1BD0[2]; /* saved director override slots */
extern s32 D_001F1BD8[2]; /* saved race override slots */
extern u32 D_001F1CC8[2]; /* per-player camera state flags */
extern void cam_target_rig_init(void); /* func_00156F00 */

/*
 * cam_director_sys_init (@orig func_0015D510)
 *
 * Clears camera zone lists, per-player override slots, and mode flags, then
 * tail-calls cam_target_rig_init.
 */
void cam_director_sys_init(void)
{
    s32 i;
    D_001F1B84 = 0;
    D_001F1B88 = 0;
    for (i = 0; i < 2; i++) {
        D_001F1CC8[i] = 0;
        D_001F1BD8[i] = -1;
        D_001F1BD0[i] = -1;
    }
    D_001F1BCC = 0;
    D_001F1BC8 = 0;
    cam_target_rig_init();
}
