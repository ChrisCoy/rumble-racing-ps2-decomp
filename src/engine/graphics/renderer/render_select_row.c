/* @orig func_0012DF10 0x0012DF10 */
#include "ps2types.h"
/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")


extern u8 *g_render_state;
extern void render_reset_cursor(void);

void render_select_row(u32 val)
{
    *(u32 *)(g_render_state + 0x614) = val;
    render_reset_cursor();
}
