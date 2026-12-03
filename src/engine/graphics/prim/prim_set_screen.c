/* @orig func_00170580 0x00170580 */
#include "ps2types.h"
#include "engine/graphics/prim.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern PrimContext *g_prim_ctx; /* D_001EB0B0 */
extern void prim_update_matrices(void); /* func_00170400 */

/**
 * prim_set_screen - set framebuffer dimensions and aspect scales, then rebuild projection matrices.
 *
 * 7 callers.
 * @orig func_00170580
 */
void prim_set_screen(u32 screen_w, u32 screen_h, f32 aspect_x, f32 aspect_y)
{
    PrimContext *ctx = g_prim_ctx;
    ctx->screen_w = (s32)screen_w;
    ctx->screen_h = (s32)screen_h;
    ctx->aspect_x = aspect_x;
    ctx->aspect_y = aspect_y;
    prim_update_matrices();
}
