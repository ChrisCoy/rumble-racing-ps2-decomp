/* @orig func_00154A10 0x00154A10 */
#include "ps2types.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void heap_free(u32 ptr); /* func_00121230 */

/**
 * camera_destroy - free a Camera object via heap_free.
 *
 * 3 callers (func_001670A0, func_00183190, func_001B5EF0).
 * @orig func_00154A10
 */
void camera_destroy(u32 cam)
{
    heap_free(cam);
}
