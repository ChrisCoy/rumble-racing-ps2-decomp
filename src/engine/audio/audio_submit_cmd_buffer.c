/* @orig func_001ABA00 0x001ABA00 */
#include "ps2types.h"

extern void audio_cmd_buf_clear(s32 buf_index); /* func_001AB440 */
extern s32 util_mem_copy(void *dst, void *src, s32 size); /* func_00120330 */
extern void audio_iop_submit(s32 kind, void *buf, s32 size, s32 a3); /* func_001B6290 */

#define AUDIO_CMD_BUF_IDX     (*(s32 *)(ps2_gp + 0x1AE4))
#define AUDIO_XFER_IN_FLIGHT  (*(s32 *)(ps2_gp + 0x1AE8))
#define AUDIO_XFER_DONE       (*(s32 *)(ps2_gp + 0x1AEC))
#define AUDIO_FRAME_TICKS     (*(s32 *)(ps2_gp + 0x0BC8))
#define AUDIO_STATE_BLOCK     ((u8 *)(ps2_gp + 0x1FD0))
#define AUDIO_SCALED_TICKS    (*(s32 *)(ps2_gp + 0x1FDC))
#define AUDIO_IOP_READY       (*(volatile s32 *)(ps2_gp + 0x1FE8))

#define AUDIO_CMD_QUEUE_BASE   0x2400C0
#define AUDIO_CMD_QUEUE_STRIDE 0xCC0

/**
 * audio_submit_cmd_buffer - submit the active 0xCC0-byte audio command buffer to IOP and swap buffers.
 *
 * Waits for AUDIO_IOP_READY, copies the 16-byte volume/mode state block ($gp+0x1FD0) into
 * buf+4, submits the buffer via audio_iop_submit(5, buf, 0xCC0, 0), toggles AUDIO_CMD_BUF_IDX,
 * and resets the newly active buffer via func_001AB440.
 * 5 callers (audio_flush, audio_stop_music_stream, audio_stop_speech_stream, 001AB4A0, 001AB5F0).
 * @orig func_001ABA00
 */
void audio_submit_cmd_buffer(void) {
    u8 *buf;
    s32 waiting;

    buf = (u8 *)(AUDIO_CMD_QUEUE_BASE + AUDIO_CMD_BUF_IDX * AUDIO_CMD_QUEUE_STRIDE);

    waiting = 0;
    while (AUDIO_IOP_READY == 0) {
        if (!waiting) {
            waiting = 1;
        }
    }

    AUDIO_SCALED_TICKS = (s32)((f32)AUDIO_FRAME_TICKS * 0.25f);
    AUDIO_IOP_READY = 0;

    util_mem_copy(buf + 4, AUDIO_STATE_BLOCK, 0x10);

    AUDIO_XFER_DONE = 0;
    AUDIO_XFER_IN_FLIGHT = 1;

    audio_iop_submit(5, buf, AUDIO_CMD_QUEUE_STRIDE, 0);

    AUDIO_CMD_BUF_IDX ^= 1;
    audio_cmd_buf_clear(AUDIO_CMD_BUF_IDX);
}
