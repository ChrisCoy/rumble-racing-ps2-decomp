/* @orig func_00170390 0x00170390 */
#include "ps2types.h"
#include "engine/graphics/prim.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern PrimContext *D_001eb0b0; /* lowercase symbol kept for exact relocation match */
extern void prim_update_matrices(void); /* func_00170400 */

/**
 * prim_get_viewport - copy the primitive renderer's current viewport rect and tail-call prim_update_matrices.
 *
 * Caller: func_001CAA30.
 * @orig func_00170390
 */
void prim_get_viewport(u32 *out_x, u32 *out_y, u32 *out_w, u32 *out_h) {
    PrimContext *ctx = D_001eb0b0;

    *out_x = (u32)ctx->vp_x;
    *out_y = (u32)ctx->vp_y;
    *out_w = (u32)ctx->vp_w;
    *out_h = (u32)ctx->vp_h;
    prim_update_matrices();
}
