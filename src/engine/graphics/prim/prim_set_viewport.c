/* @orig func_00170370 0x00170370 */
#include "ps2types.h"
#include "engine/graphics/prim.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern PrimContext *g_prim_ctx; /* D_001EB0B0 */
extern void prim_update_matrices(void); /* func_00170400 */

/**
 * prim_set_viewport - set the primitive renderer's viewport rectangle and rebuild projection matrices.
 *
 * 22 callers.
 * @orig func_00170370
 */
void prim_set_viewport(u32 x, u32 y, u32 w, u32 h)
{
    PrimContext *ctx = g_prim_ctx;
    ctx->vp_x = (s32)x;
    ctx->vp_y = (s32)y;
    ctx->vp_w = (s32)w;
    ctx->vp_h = (s32)h;
    prim_update_matrices();
}
