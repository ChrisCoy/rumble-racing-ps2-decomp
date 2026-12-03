/* @orig func_001ABFA0 0x001ABFA0 */
#include "ps2types.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void audio_reset_and_send_cmd(u32 opcode); /* func_001ABF00 */

/**
 * audio_reset_all - stop all audio streams and send reset command opcode 0x19.
 *
 * 2 callers (func_00164D80, func_00165C80).
 * @orig func_001ABFA0
 */
void audio_reset_all(void)
{
    audio_reset_and_send_cmd(0x19);
}
