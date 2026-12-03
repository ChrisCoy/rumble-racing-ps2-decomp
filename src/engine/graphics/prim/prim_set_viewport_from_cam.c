/* @orig func_001703C0 0x001703C0 */
#include "ps2types.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

typedef struct CamViewportRect {
    u8 pad_000[0x428];
    f32 w;                /* 0x428 */
    f32 h;                /* 0x42C */
    u8 pad_430[0x8];
    f32 x;                /* 0x438 */
    f32 y;                /* 0x43C */
} CamViewportRect;

extern void prim_set_viewport(s32 x, s32 y, s32 w, s32 h); /* func_00170370 */

/**
 * prim_set_viewport_from_cam - convert float viewport fields (+0x428..+0x43C) to s32 and call prim_set_viewport.
 *
 * 9 callers.
 * @orig func_001703C0
 */
void prim_set_viewport_from_cam(const CamViewportRect *cam)
{
    prim_set_viewport((s32)cam->x, (s32)cam->y, (s32)cam->w, (s32)cam->h);
}
