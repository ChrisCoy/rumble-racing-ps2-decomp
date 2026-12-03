/* @orig func_001AB860 0x001AB860 */
#include "ps2types.h"

extern void audio_speech_on_iop_done(void); /* func_001ACA50 */
extern void audio_iop_send_ack(u8 arg0, u32 arg1); /* func_001B66E0 */
extern void audio_iop_music_ring_reset(void); /* func_001B68B0 */
extern void audio_iop_music_ring_dec(void); /* func_001B68E0 */
extern void audio_iop_vagb_ring_dec(void); /* func_001B6910 */
extern void audio_iop_speech_ring_reset(void); /* func_001B6940 */
extern void audio_iop_speech_ring_dec(void); /* func_001B6960 */

#define AUDIO_XFER_IN_FLIGHT  (*(volatile s32 *)(ps2_gp + 0x1AE8))
#define AUDIO_XFER_DONE       (*(volatile s32 *)(ps2_gp + 0x1AEC))
#define AUDIO_REPLY_STATE     (GP8(0x1FAC))
#define AUDIO_REPLY_KIND      (GP8(0x1FAD))
#define AUDIO_REPLY_ARG       (GP8(0x1FAE))
#define AUDIO_REPLY_BUF       ((u8 *)GP32(0x1FB0))
#define AUDIO_STATE_BYTE_0    (GP8(0x1FD0))
#define AUDIO_STATE_BYTE_4    (GP8(0x1FD4))
#define AUDIO_STATE_BYTE_6    (GP8(0x1FD6))
#define AUDIO_STATE_BYTE_9    (GP8(0x1FD9))
#define AUDIO_STATE_BYTE_11   (GP8(0x1FDB))

/**
 * audio_poll_iop_reply - wait for an in-flight IOP audio command transfer and process its reply.
 *
 * When AUDIO_REPLY_STATE == 3 and AUDIO_REPLY_KIND == 5, copies updated status bytes from
 * AUDIO_REPLY_BUF into $gp+0x1FD0..DB, dispatches each 0x40-byte reply entry (opcodes 2, 6, 7,
 * 8, 12, 13), clears AUDIO_REPLY_STATE, and notifies func_001B66E0. Returns 1 if processed.
 * 5 callers (audio_flush, audio_stop_music_stream, audio_stop_speech_stream, 001AB4A0, 001AB5F0).
 * @orig func_001AB860
 */
s32 audio_poll_iop_reply(void)
{
    u8 *data;
    u8 *entry;
    s32 count;
    s32 i;

    if (AUDIO_XFER_IN_FLIGHT != 0) {
        while (AUDIO_XFER_DONE == 0) {
            /* busy wait */
        }
    }
    AUDIO_XFER_IN_FLIGHT = 0;
    AUDIO_XFER_DONE = 0;

    if (AUDIO_REPLY_STATE != 3) {
        return 0;
    }

    if (AUDIO_REPLY_KIND == 5) {
        data = AUDIO_REPLY_BUF;
        entry = data + 0x40;

        AUDIO_STATE_BYTE_4 = data[8];
        AUDIO_STATE_BYTE_6 = data[10];
        AUDIO_STATE_BYTE_9 = data[13];
        AUDIO_STATE_BYTE_11 = data[15];
        AUDIO_STATE_BYTE_0 = data[4];

        count = *(s32 *)data;
        for (i = 0; i < count; i++) {
            switch (*entry) {
            case 8:
                audio_iop_vagb_ring_dec();
                break;
            case 13:
                audio_iop_speech_ring_reset();
                break;
            case 12:
                audio_iop_speech_ring_dec();
                break;
            case 7:
                audio_iop_music_ring_reset();
                break;
            case 6:
                audio_iop_music_ring_dec();
                break;
            case 2:
                audio_speech_on_iop_done();
                break;
            default:
                break;
            }
            entry += 0x40;
        }
    }

    AUDIO_REPLY_STATE = 0;
    audio_iop_send_ack(AUDIO_REPLY_ARG, 0);

    return 1;
}
