#include "ps2types.h"

/* @orig func_001AC700 0x001AC700 */
/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void audio_iop_send_ctrl(u32 cmd, u32 arg); /* func_001B62A0 */

/* Sends IOP audio control sync (0, 0). */
void audio_iop_sync_ctrl(void)
{
    audio_iop_send_ctrl(0, 0);
}
