/* @orig func_001B62A0 0x001B62A0 */
#include "ps2types.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern s32 audio_iop_enqueue(u8 kind, u32 addr, u32 size, s32 a3, u8 ctrl_arg); /* func_001B62C0 */

/**
 * audio_iop_send_ctrl - send a kind-6 control command to the IOP audio driver.
 *
 * 3 callers (func_001AC700, audio_start_music_stream, func_001ACAD0).
 * @orig func_001B62A0
 */
void audio_iop_send_ctrl(u32 ctrl_arg, u32 a3)
{
    audio_iop_enqueue(6, 0, 0, (s32)a3, (u8)ctrl_arg);
}
