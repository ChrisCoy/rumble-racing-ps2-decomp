#include "ps2types.h"
#include "engine/graphics/gs_vram.h"

extern void heap_reset_ranges(void);                       /* func_001211A0 */
extern void race_render_stub_init(void); /* func_001641B0 */
extern s32  gs_get_vram_layout(s32 *out_base, s32 *out_end); /* func_00122840 */
extern void gs_vram_init(void *alloc, s32 end_blk, s32 base_blk); /* func_0012A790 */
extern void text_manager_init(void);                       /* func_0012B200 */
extern void vu1_init_all(void); /* func_001B9BC0 */
extern void gs_ot_init(void);                              /* func_0012BF20 */
extern void render_init(void);                             /* func_0012D4F0 */
extern void prim_init(void);                               /* func_0016FCE0 */
extern void ipu_img_init(void); /* func_001A8350 */

extern u8 D_001F0260[]; /* small-block GS VRAM allocator ($gp-0x1490) */

/*
 * Initializes the frontend/sub-loop graphics stack: resets the heap ranges,
 * initializes the small-block and dual texture GS VRAM allocators, text manager,
 * GS ordering table, renderer state, primitive renderer, and FMV context.
 */
void frontend_gfx_init(void)
{
    s32 tex_base;
    s32 tex_end;
    s32 small_base;
    s32 i;
    u8 *ptr;

    heap_reset_ranges();
    race_render_stub_init();
    small_base = gs_get_vram_layout(&tex_base, &tex_end);
    gs_vram_init(D_001F0260, 0x4000, small_base);

    ptr = (u8 *)0x001FD0B0;
    for (i = 0; i < 2; i++) {
        gs_vram_init(ptr, tex_end + 1, tex_base);
        ptr += sizeof(GsVramAlloc);
    }

    text_manager_init();
    vu1_init_all();
    gs_ot_init();
    render_init();
    prim_init();
    ipu_img_init();
}
