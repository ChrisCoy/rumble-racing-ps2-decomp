/* @orig func_001A0040 0x001A0040 */
#include "ps2types.h"

extern u32 D_001EF384; /* -0x236c($gp): global frame counter */
extern void render_select_row(u32 frame_parity); /* func_0012DC90 */
extern void gs_ot_begin_frame(u32 frame_parity); /* func_0012BF20 */
extern void prim_select_frame(u32 frame_parity); /* func_0016FD30 */
extern void scene_vis_set_param(u32 frame_parity); /* func_0016B080 */

/**
 * gfx_begin_frame - select double-buffer parity (D_001EF384 & 1) across render, GS OT, and prim_draw.
 *
 * 2 callers (func_00167580, func_00183750).
 * @orig func_001A0040
 */
void gfx_begin_frame(void) {
    render_select_row(D_001EF384 & 1);
    gs_ot_begin_frame(D_001EF384 & 1);
    prim_select_frame(D_001EF384 & 1);
    scene_vis_set_param(D_001EF384 & 1);
}
