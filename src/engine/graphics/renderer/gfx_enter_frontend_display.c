#include "ps2types.h"

extern void gs_reset_display_frame(void); /* func_001CC370 */
extern void gfx_init_frame_state(void);   /* func_001CC5E0 */

/*
 * gfx_enter_frontend_display (@orig func_001CCE60)
 *
 * Switches GS to NTSC interlaced frame mode (ffmode=0) and initializes
 * frontend frame render state.
 */
void gfx_enter_frontend_display(void)
{
    gs_reset_display_frame();
    gfx_init_frame_state();
}
