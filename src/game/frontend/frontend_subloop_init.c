#include "ps2types.h"

extern void frontend_gfx_init(void);       /* func_001CFEB0 */
extern void text_load_default_font(u32 slot); /* func_0012B140 */
extern void text_set_font(u32 slot);       /* func_0012B370 */

/* Initializes graphics and loads/selects default font 0 for a frontend sub-loop. */
void frontend_subloop_init(void)
{
    frontend_gfx_init();
    text_load_default_font(0);
    text_set_font(0);
}
