/* @orig func_00169AF0 0x00169AF0 */
#include "ps2types.h"

extern void gfx_scene_submit_node(u32 arg0, u32 arg1, u32 arg2);
extern void gs_ot_add_ref(void *ptr, s32 qwc);

extern u8 D_001F2440;

/*
 * Submits a debris scene node and enqueues per-chunk VIF DMA references onto
 * the GS ordering table.
 */
void debris_submit_vif_batches(u32 arg0, u32 arg1, u32 arg2, u8 *batch_hdr, u8 *chunk_xforms, u8 *shared_tail)
{
    s32 chunk_count;
    u8 *geom_ptr;
    u8 *xform_ptr;
    u8 *tail_ptr;

    gfx_scene_submit_node(arg0, arg1, arg2);

    geom_ptr = batch_hdr + 0x10;
    chunk_count = *(s32 *)(batch_hdr + 8);

    xform_ptr = chunk_xforms;
    tail_ptr = shared_tail;

    while (chunk_count != 0) {
        gs_ot_add_ref((void *)&D_001F2440, 1);
        gs_ot_add_ref(geom_ptr, 0x67);
        gs_ot_add_ref(xform_ptr, 0x18);
        gs_ot_add_ref(tail_ptr, 0x12);
        gs_ot_add_ref((void *)(&D_001F2440 - 0x10), 1);

        chunk_count--;
        xform_ptr += 0x180;
        geom_ptr += 0x7f0;
    }
}
