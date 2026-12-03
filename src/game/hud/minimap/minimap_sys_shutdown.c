/* @orig func_001CA060 0x001CA060 */
#include "ps2types.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern u8 *D_001ED9F0;
extern void heap_free(u32 ptr);

/**
 * Shuts down the minimap subsystem by freeing its VIF buffer at `D_001ED9F0+0x04`.
 *
 * @orig func_001CA060
 */
void minimap_sys_shutdown(void)
{
    heap_free(*(u32 *)(D_001ED9F0 + 4));
}
