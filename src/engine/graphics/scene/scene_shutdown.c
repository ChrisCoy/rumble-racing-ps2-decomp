#include "ps2types.h"

/* @orig func_0016B070 0x0016B070 */
/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void scene_views_shutdown(void); /* func_0016AF80 */

/* Shuts down the scene manager by releasing all viewport visibility tables. */
void scene_shutdown(void)
{
    scene_views_shutdown();
}
