/* @orig func_00166CB0 0x00166CB0 */
#include "ps2types.h"

extern u32 D_001EF384;
extern void render_select_row(u32 parity);
extern void gs_ot_begin_frame(u32 parity);
extern void prim_select_frame(u32 parity);
extern void scene_vis_set_param(u32 parity);

/**
 * Selects the current double-buffer frame parity (`D_001EF384 & 1`) across the
 * render, GS ordering-table, primitive, and scene-visibility subsystems.
 *
 * @orig func_00166CB0
 */
void race_select_frame_buffers(void)
{
    render_select_row(D_001EF384 & 1);
    gs_ot_begin_frame(D_001EF384 & 1);
    prim_select_frame(D_001EF384 & 1);
    scene_vis_set_param(D_001EF384 & 1);
}
