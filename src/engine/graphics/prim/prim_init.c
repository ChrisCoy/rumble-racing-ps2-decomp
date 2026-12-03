/* @orig func_0016FC80 0x0016FC80 */
#include "ps2types.h"
#include "engine/graphics/prim.h"

extern void prim_alloc_dma_pool(void); /* func_0016FC40 */
extern void prim_update_matrices(void); /* func_00170400 */
extern void prim_set_screen(s32 w, s32 h, f32 aspect_x, f32 aspect_y); /* func_00170580 */
extern void prim_set_viewport(s32 x, s32 y, s32 w, s32 h); /* func_00170370 */
extern void prim_select_frame(u32 frame_idx); /* func_0016FD30 */

extern PrimContext *g_prim_ctx; /* D_001EB0B0 (-0x6640($gp)) */

/**
 * prim_init - initialize the immediate-mode 2D/3D primitive renderer.
 *
 * Allocates the double-buffered GIF packet pool, sets default scale (1.0, 1.0), screen
 * (512x224, aspect 1.0 x 0.5), viewport (0, 0, 512, 448), default colour (0.5, 0.5, 0.5, 1.0),
 * clears custom_matrix, and selects frame buffer 0.
 * 3 callers (func_00165260, func_00165780, func_001CFEB0).
 * @orig func_0016FC80
 */
void prim_init(void) {
    prim_alloc_dma_pool();

    g_prim_ctx->scale_x = 1.0f;
    g_prim_ctx->scale_y = 1.0f;
    prim_update_matrices();

    g_prim_ctx->custom_matrix = NULL;
    prim_set_screen(512, 224, 1.0f, 0.5f);
    prim_set_viewport(0, 0, 512, 448);

    g_prim_ctx->default_color_f[0] = 0.5f;
    g_prim_ctx->default_color_f[1] = 0.5f;
    g_prim_ctx->default_color_f[2] = 0.5f;
    g_prim_ctx->default_color_f[3] = 1.0f;

    prim_select_frame(0);
}
