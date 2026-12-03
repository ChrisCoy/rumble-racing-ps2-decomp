/* @orig func_001B66E0 0x001B66E0 */
#include "ps2types.h"
#include "engine/audio/audio_iop.h"
/* Tail-call thunk: keep frameless jump to match original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void iop_sif_send_cmd_sync(s32 cmd, void *pkt, s32 size, s32 a3, s32 a4, s32 a5, s32 wait, u32 is_interrupt);

/* Sends an ACK packet (status=3) for reply slot `slot_idx` in the table at $gp+0x2990 to the IOP. */
void audio_iop_send_ack(u32 slot_idx, u32 is_interrupt) {
    u8 *pkt = (u8 *)(ps2_gp + 0x2990 + ((slot_idx & 0xff) << 6));
    pkt[0x1c] = AUDIO_IOP_JOB_ACK;
    iop_sif_send_cmd_sync(0, pkt, sizeof(AudioIopJob), 0, 0, 0, 0, is_interrupt);
}
