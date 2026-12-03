/* @orig func_001AB7D0 0x001AB7D0 */
#include "ps2types.h"

extern void *audio_cmd_alloc(s32 opcode); /* func_001ABFB0 */

/**
 * audio_play_ui_sfx - enqueue audio command 0x21 (play UI/menu sound effect).
 *
 * 19 callers.
 * @orig func_001AB7D0
 */
void audio_play_ui_sfx(s16 sfx_id, u8 param) {
    u8 *cmd = (u8 *)audio_cmd_alloc(0x21);
    if (cmd != NULL) {
        cmd[1] = 1;
        *(s16 *)(cmd + 2) = sfx_id;
        cmd[4] = param;
    }
}
