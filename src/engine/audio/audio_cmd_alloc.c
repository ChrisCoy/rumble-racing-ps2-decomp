/* @orig func_001ABFB0 0x001ABFB0 */
#include "ps2types.h"

extern void *util_mem_set(void *dst, s32 val, u32 size); /* func_001209B0 */
extern s32 D_00001AE4; /* active audio command buffer index */

#define AUDIO_CMD_QUEUE_BASE   ((u8 *)0x002400C0)
#define AUDIO_CMD_QUEUE_STRIDE 0xCC0
#define AUDIO_CMD_MAX_COUNT    40
#define AUDIO_CMD_SLOT_SIZE    0x40

/**
 * audio_cmd_alloc - allocate a zeroed 0x40-byte audio command packet in the active IOP command queue.
 *
 * Increments the command count at AUDIO_CMD_QUEUE_BASE + D_00001AE4 * 0xCC0; if <= 40, zeroes
 * the slot, writes `opcode` to byte 0, and returns the packet pointer. Otherwise rolls back
 * the count and returns NULL.
 * 24 callers across the audio subsystem.
 * @orig func_001ABFB0
 */
void *audio_cmd_alloc(u8 opcode) {
    s32 *count_ptr;
    s32 count;
    u8 *cmd;

    count_ptr = (s32 *)(AUDIO_CMD_QUEUE_BASE + (D_00001AE4 * AUDIO_CMD_QUEUE_STRIDE));
    *count_ptr += 1;
    count = *count_ptr;
    if (count < AUDIO_CMD_MAX_COUNT + 1) {
        cmd = (u8 *)count_ptr + ((count - 1) * AUDIO_CMD_SLOT_SIZE) + AUDIO_CMD_SLOT_SIZE;
        util_mem_set(cmd, 0, AUDIO_CMD_SLOT_SIZE);
        *cmd = opcode;
        return cmd;
    } else {
        *count_ptr = count - 1;
        return NULL;
    }
}
