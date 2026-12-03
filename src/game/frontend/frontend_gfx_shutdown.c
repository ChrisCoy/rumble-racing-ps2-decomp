#include "ps2types.h"
#include "engine/graphics/gs_vram.h"

extern void ipu_img_shutdown(void); /* func_001A8390 */
extern void prim_shutdown(void);         /* func_0016FD20 */
extern void render_free_buffers(void);   /* func_0012DD60 */
extern void gs_ot_shutdown(void);        /* func_0012C120 */
extern void text_manager_shutdown(void); /* func_0012B280 */
extern void gs_vram_shutdown_noop(void); /* func_0012A9E0 */
extern void race_render_stub_shutdown(void); /* func_001641C0 */
extern void heap_shutdown_noop(void); /* func_00120C30 */

extern u8 g_gs_vram_texture_allocs[]; /* D_001FD0B0 */
extern u8 D_FFFFEB70;

/* Tears down the frontend/sub-loop graphics stack initialized by frontend_gfx_init. */
void frontend_gfx_shutdown(void)
{
    s32 i;
    u8 *ptr;

    ipu_img_shutdown();
    prim_shutdown();
    render_free_buffers();
    gs_ot_shutdown();
    text_manager_shutdown();

    gs_vram_shutdown_noop();

    ptr = g_gs_vram_texture_allocs;
    for (i = 0; i < 2; i++) {
        gs_vram_shutdown_noop();
        ptr += sizeof(GsVramAlloc);
    }

    race_render_stub_shutdown();
    heap_shutdown_noop();
}
