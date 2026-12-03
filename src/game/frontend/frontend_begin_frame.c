#include "ps2types.h"

extern u32 D_001EF384; /* GS frame counter */
extern void render_select_row(u32 frame_idx);  /* func_0012D480 */
extern void gs_ot_begin_frame(u32 frame_idx);  /* func_0012BA40 */
extern void prim_select_frame(u32 frame_idx);  /* func_0016FD40 */

/* Begins a new frontend frame by selecting double-buffer slot (D_001EF384 & 1). */
void frontend_begin_frame(void)
{
    render_select_row(D_001EF384 & 1);
    gs_ot_begin_frame(D_001EF384 & 1);
    prim_select_frame(D_001EF384 & 1);
}
