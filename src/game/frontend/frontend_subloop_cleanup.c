#include "ps2types.h"

extern void text_font_unload(s32 slot);    /* func_0012B330 */
extern void frontend_gfx_shutdown(void);   /* func_001CFF60 */

/* Unloads default font 0 and shuts down the frontend sub-loop graphics stack. */
void frontend_subloop_cleanup(void)
{
    text_font_unload(0);
    frontend_gfx_shutdown();
}
