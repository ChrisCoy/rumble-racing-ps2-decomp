#include "ps2types.h"

/* Parameter order matches work/001B5F40/candidate.c: f12, a0, a1, a2, a3, t0. */
extern s32 shadow_cull_sphere(f32 radius, void *view, f32 *eye_pos, f32 *bounds_pos, f32 *bounds_ext, u8 *cull_out);
extern void gs_ot_select_layer(s32 layer);                /* func_0012C1B0 */
extern void gs_ot_set_mode(s32 mode, f32 depth);          /* func_0012C270 */
extern void shadow_setup_gs_state(u32 shadow, u32 view);  /* func_001CDED0 */
extern void gs_ot_add_ref(void *dma_chain, s32 qwc);      /* func_0012C290 */
extern void shadow_flush_render_state(void);

#define SHADOW_BUF_STRIDE 0x12C0

/*
 * shadow_draw_cached (@orig func_001CED60)
 *
 * Frustum-culls a cached projected shadow object against the view; if visible
 * and non-empty (+0x2580 qwc != 0), sets up GS layer 1 / mode 2 and submits
 * its active double-buffered DMA chain (+0x2584 * 0x12C0).
 */
void shadow_draw_cached(u8 *shadow, u32 view, f32 *eye_pos)
{
    s32 qwc = *(s32 *)(shadow + 0x2580);
    if (qwc != 0) {
        f32 radius = *(f32 *)(shadow + 0x25a0);
        if (shadow_cull_sphere(radius, (void *)view, eye_pos, (f32 *)(shadow + 0x2590), (f32 *)(shadow + 0x25a8),
                          shadow + 0x25a4) != 0) {
            gs_ot_select_layer(1);
            gs_ot_set_mode(2, 0.0f);
            shadow_setup_gs_state((u32)shadow, view);
            {
                s32 buf_idx = *(s32 *)(shadow + 0x2584);
                s32 chain_qwc = *(s32 *)(shadow + 0x2580);
                u8 *dma_chain = shadow + (buf_idx * SHADOW_BUF_STRIDE);
                gs_ot_add_ref(dma_chain, chain_qwc);
            }
            shadow_flush_render_state();
        }
    }
}
