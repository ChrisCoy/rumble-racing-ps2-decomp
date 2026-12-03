/* @orig func_001001D0 0x001001D0 */
#include "ps2types.h"

/**
 * gs_get_graph_state - returns the address of the libgraph state block (interlace, output mode,
 * field, GS revision, vblank handler active/id - see struct GsState in sceGsResetGraph).
 * Called by sceGsResetGraph, sceGsSetDefDispEnv, sceGsPutDispEnv, sceGszbufaddr, sceGsSyncV and
 * sceGsSetDefDBuffDc. The block lives at a fixed address, so this is just a constant.
 * @orig func_001001D0
 */
void *gs_get_graph_state(void)
{
    return (void *)0x001DB490;
}
