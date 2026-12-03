#include "ps2types.h"

extern void gfx_clear_frame_pass(void);   /* func_001CC410 */
extern void gs_reset_display_field(void); /* func_001CC3D0 */

/*
 * gfx_enter_race_display (@orig func_001CCE90)
 *
 * Runs the race clear-frame pass and switches GS to interlaced field mode
 * (ffmode=1).
 */
void gfx_enter_race_display(void)
{
    gfx_clear_frame_pass();
    gs_reset_display_field();
}
