/* @orig func_001B6290 0x001B6290 */
#include "ps2types.h"

/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern s32 audio_iop_enqueue(u8 kind, u32 addr, u32 size, s32 a3, u8 ctrl_arg); /* func_001B62C0 */

/**
 * audio_iop_submit - enqueue a 4-argument IOP audio DMA/RPC request (ctrl_arg = 0).
 *
 * Kinds: 0=Cvkh, 1=Cvkb, 2=Cshd, 3=VAGM music chunk, 4=VAGB speech chunk, 5=0xCC0 cmd buffer.
 * 5 callers (audio_submit_cmd_buffer, RR_HandleAudioBank, audio_submit_music_chunk,
 * audio_submit_vagb_chunk, func_001ACB30).
 * @orig func_001B6290
 */
s32 audio_iop_submit(u8 kind, u32 addr, u32 size, s32 a3)
{
    return audio_iop_enqueue(kind, addr, size, a3, 0);
}
